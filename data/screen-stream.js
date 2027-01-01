const protocolVersion = 1;
const baudRate = 460800;
const commands = { info: 1, raw: 2, rle: 3, stop: 4 };
const frameInterval = 1000 / 15;

export function makePacket(command, sequence, payload) {
  const data = new Uint8Array(7 + payload.length);
  data.set([80, 83, protocolVersion, command, sequence]);
  data.set(payload, 5);
  let first = 0;
  let second = 0;
  for (let i = 0; i < data.length - 2; i++) {
    first = (first + data[i]) % 255;
    second = (second + first) % 255;
  }
  data.set([first, second], data.length - 2);

  // COBS reserves zero for the opening and closing delimiters.
  const wire = new Uint8Array(data.length + Math.floor(data.length / 254) + 3);
  let codeAt = 1;
  let writeAt = 2;
  let code = 1;
  for (const byte of data) {
    if (byte !== 0) {
      wire[writeAt++] = byte;
      code++;
      if (code !== 255) continue;
    }
    wire[codeAt] = code;
    codeAt = writeAt++;
    code = 1;
  }
  wire[codeAt] = code;
  return wire.subarray(0, writeAt + 1);
}

export function encodeFrame(rgba) {
  const raw = new Uint8Array(rgba.length / 4);
  for (let i = 0, j = 0; i < raw.length; i++, j += 4) {
    raw[i] = (rgba[j] & 0xe0) | ((rgba[j + 1] & 0xe0) >> 3) | (rgba[j + 2] >> 6);
  }
  const runs = new Uint8Array(raw.length);
  let length = 0;
  for (let i = 0; i < raw.length;) {
    const color = raw[i];
    let count = 1;
    while (count < 255 && raw[i + count] === color) count++;
    if (length + 2 >= raw.length) return { command: commands.raw, bytes: raw };
    runs[length++] = count;
    runs[length++] = color;
    i += count;
  }
  return { command: commands.rle, bytes: runs.subarray(0, length) };
}

class ScreenSerial {
  constructor(port, onDisconnect) {
    this.port = port;
    this.reader = port.readable.getReader();
    this.writer = port.writable.getWriter();
    this.sequence = 0;
    this.pending = null;
    this.closing = false;
    this.reading = this.readReplies().catch(error => {
      this.readError = error;
      this.pending?.reject(error);
      if (!this.closing) onDisconnect(error);
    }).finally(() => this.reader.releaseLock());
  }

  async readReplies() {
    const decoder = new TextDecoder();
    let line = "";
    while (!this.closing) {
      const { value, done } = await this.reader.read();
      if (done) throw new Error("USB connection ended.");
      const parts = decoder.decode(value, { stream: true }).split("\n");
      for (let i = 0; i < parts.length - 1; i++) {
        this.handleReply(line + parts[i]);
        line = "";
      }
      line = (line + parts[parts.length - 1]).slice(-128);
    }
  }

  handleReply(line) {
    const pending = this.pending;
    const match = /^PROTO-SCREEN (\d+) (\d+) (INFO|OK|ERROR)(?: (\d+) (\d+))?$/.exec(line.trim());
    if (!pending || !match || Number(match[2]) !== pending.sequence) return;
    if (Number(match[1]) !== protocolVersion) {
      pending.reject(new Error("The board and dashboard use different USB protocol versions."));
    } else if (pending.command === commands.info && match[3] === "INFO" && +match[4] > 0 && +match[5] > 0) {
      pending.resolve({ width: Number(match[4]), height: Number(match[5]) });
    } else if (pending.command !== commands.info && match[3] === "OK") {
      pending.resolve();
    } else {
      pending.reject(new Error("The board rejected the USB request."));
    }
  }

  async request(command, payload = new Uint8Array(0), timeout = 1500) {
    if (this.readError) throw this.readError;
    const sequence = this.sequence++ & 255;
    const packet = makePacket(command, sequence, payload);
    let timer;
    const reply = new Promise((resolve, reject) => {
      this.pending = { command, sequence, resolve, reject };
      timer = setTimeout(() => reject(new DOMException("The board did not reply.", "TimeoutError")), timeout);
    });
    try {
      const [, result] = await Promise.all([this.writer.write(packet), reply]);
      return result;
    } finally {
      clearTimeout(timer);
      this.pending = null;
    }
  }

  async getDisplaySize() {
    // Some USB-to-serial adapters reset the board when the port opens.
    for (let attempt = 0; attempt < 5; attempt++) {
      try {
        return await this.request(commands.info, undefined, 1200);
      } catch (error) {
        if (error.name !== "TimeoutError" || this.readError) throw error;
      }
    }
    throw new Error("No response from the board. Select its USB serial port and check that screen-streaming firmware is installed.");
  }

  async close() {
    this.closing = true;
    this.pending?.reject(new Error("USB connection closed."));
    await Promise.allSettled([this.reader.cancel(), this.writer.abort(), this.reading]);
    this.writer.releaseLock();
    await this.port.close();
  }
}

function setupScreenStream() {
  const get = id => document.getElementById("screen" + id);
  const status = get("Status");
  if (!window.isSecureContext) {
    get("Setup").hidden = false;
    return;
  }
  if (!navigator.serial || !navigator.mediaDevices?.getDisplayMedia) {
    status.textContent = "USB screen streaming requires screen sharing and Web Serial. Open the dashboard in desktop Chrome or Edge.";
    return;
  }

  const connect = get("Connect");
  const disconnect = get("Disconnect");
  const choose = get("Choose");
  const start = get("Start");
  const stop = get("Stop");
  const preview = get("Preview");
  const fit = get("Fit");
  const source = get("Source");
  const video = get("Video");
  const overlay = get("Crop");
  const cropControls = get("CropControls");
  const fields = ["CropX", "CropY", "CropWidth", "CropHeight"].map(get);
  const output = get("Output");
  const context = output.getContext("2d", { alpha: false, willReadFrequently: true });

  let connection = null;
  let capture = null;
  let busy = false;
  let streaming = false;
  let timer;
  let inFlight;
  let drag;
  let crop = { x: 0, y: 0, width: 1, height: 1 };
  const clamp = (value, min, max) => Math.min(Math.max(value, min), max);

  function refreshControls() {
    connect.disabled = Boolean(connection) || busy;
    disconnect.disabled = !connection || busy;
    choose.disabled = !connection || Boolean(capture) || busy;
    start.disabled = !capture || streaming || busy;
    stop.disabled = !capture || busy;
    stop.textContent = streaming ? "Stop streaming" : "Stop sharing";
    preview.hidden = !capture;
  }

  function updateCrop() {
    const isCrop = fit.value === "crop";
    source.classList.toggle("is-cropping", isCrop);
    overlay.hidden = cropControls.hidden = !isCrop;
    const percentages = Object.values(crop).map(value => Math.round(value * 1000) / 10);
    const [left, top, width, height] = percentages.map(value => value + "%");
    Object.assign(overlay.style, { left, top, width, height });
    fields.forEach((field, index) => { field.value = percentages[index]; });
  }

  function setCrop(x, y, width, height) {
    x = clamp(x, 0, 0.99);
    y = clamp(y, 0, 0.99);
    crop = { x, y, width: clamp(width, 0.01, 1 - x), height: clamp(height, 0.01, 1 - y) };
    updateCrop();
  }

  function sourcePoint(event) {
    const rect = source.getBoundingClientRect();
    return {
      x: clamp((event.clientX - rect.left) / rect.width, 0, 1),
      y: clamp((event.clientY - rect.top) / rect.height, 0, 1)
    };
  }

  fit.addEventListener("change", updateCrop);
  for (const field of fields) {
    field.addEventListener("change", () => {
      const values = fields.map((input, i) => Number.isFinite(input.valueAsNumber)
        ? input.valueAsNumber / 100 : Object.values(crop)[i]);
      setCrop(...values);
    });
  }
  source.addEventListener("pointerdown", event => {
    if (fit.value !== "crop" || !event.isPrimary || event.button !== 0) return;
    drag = sourcePoint(event);
    source.setPointerCapture(event.pointerId);
  });
  source.addEventListener("pointermove", event => {
    if (!drag || !source.hasPointerCapture(event.pointerId)) return;
    const point = sourcePoint(event);
    setCrop(Math.min(drag.x, point.x), Math.min(drag.y, point.y),
      Math.abs(drag.x - point.x), Math.abs(drag.y - point.y));
  });
  source.addEventListener("lostpointercapture", () => { drag = null; });

  function drawOutput() {
    const area = fit.value === "crop" ? crop : { x: 0, y: 0, width: 1, height: 1 };
    const width = area.width * video.videoWidth;
    const height = area.height * video.videoHeight;
    const scale = Math.min(output.width / width, output.height / height);
    const targetWidth = Math.max(1, Math.round(width * scale));
    const targetHeight = Math.max(1, Math.round(height * scale));
    context.fillStyle = "black";
    context.fillRect(0, 0, output.width, output.height);
    context.imageSmoothingQuality = "high";
    context.drawImage(video, area.x * video.videoWidth, area.y * video.videoHeight, width, height,
      Math.floor((output.width - targetWidth) / 2), Math.floor((output.height - targetHeight) / 2),
      targetWidth, targetHeight);
  }

  function clearCapture() {
    const oldCapture = capture;
    capture = null;
    streaming = false;
    clearTimeout(timer);
    oldCapture?.getTracks().forEach(track => track.stop());
    video.srcObject = null;
    refreshControls();
  }

  async function releaseConnection(serial, message) {
    if (!serial || serial !== connection) return;
    connection = null;
    status.textContent = message;
    clearCapture();
    await serial.close().catch(() => {});
  }

  async function renderFrame(currentCapture) {
    if (currentCapture !== capture) return;
    const started = performance.now();
    const serial = connection;
    try {
      if (video.readyState >= 2 && video.videoWidth && video.videoHeight) {
        drawOutput();
        if (streaming) {
          const frame = encodeFrame(context.getImageData(0, 0, output.width, output.height).data);
          inFlight = serial.request(frame.command, frame.bytes);
          try {
            await inFlight;
          } finally {
            inFlight = null;
          }
        }
      }
    } catch (error) {
      if (currentCapture === capture) await releaseConnection(serial, error.message);
      return;
    }
    if (currentCapture === capture) {
      timer = setTimeout(() => renderFrame(currentCapture), Math.max(0, frameInterval - (performance.now() - started)));
    }
  }

  async function stopCapture(message) {
    const wasStreaming = streaming;
    const serial = connection;
    clearCapture();
    try {
      if (wasStreaming) {
        await inFlight;
        if (serial === connection) await serial.request(commands.stop);
      }
      if (serial === connection) status.textContent = message;
    } catch (error) {
      await releaseConnection(serial, error.message);
    }
  }

  async function runAction(action) {
    busy = true;
    refreshControls();
    try {
      await action();
    } catch (error) {
      status.textContent = error.message;
    } finally {
      busy = false;
      refreshControls();
    }
  }

  connect.addEventListener("click", () => runAction(async () => {
    let serial;
    try {
      const port = await navigator.serial.requestPort();
      status.textContent = "Connecting to the board…";
      await port.open({ baudRate, bufferSize: 65536 });
      serial = new ScreenSerial(port, error => releaseConnection(serial, error.message));
      const { width, height } = await serial.getDisplaySize();
      connection = serial;
      output.width = width;
      output.height = height;
      get("Dimensions").textContent = width + " × " + height;
      status.textContent = "USB connected. Choose a screen, window or tab.";
    } catch (error) {
      if (serial) await serial.close().catch(() => {});
      if (error.name !== "NotFoundError") throw error;
    }
  }));
  disconnect.addEventListener("click", () => runAction(async () => {
    const serial = connection;
    await stopCapture("USB connected.");
    await releaseConnection(serial, "USB disconnected.");
  }));
  choose.addEventListener("click", () => runAction(async () => {
    const serial = connection;
    const stream = await navigator.mediaDevices.getDisplayMedia({ video: { frameRate: { ideal: 15 } }, audio: false });
    if (connection !== serial) {
      stream.getTracks().forEach(track => track.stop());
      return;
    }
    capture = stream;
    fit.value = "fit";
    setCrop(0, 0, 1, 1);
    video.srcObject = stream;
    stream.getVideoTracks()[0].addEventListener("ended", () => {
      if (capture === stream) runAction(() => stopCapture("Screen sharing ended."));
    });
    try {
      await video.play();
    } catch (error) {
      if (capture !== stream) return;
      clearCapture();
      throw error;
    }
    if (capture !== stream) return;
    status.textContent = "Source ready. Set the frame area and start streaming.";
    renderFrame(stream);
  }));
  start.addEventListener("click", () => {
    streaming = true;
    refreshControls();
    status.textContent = "Streaming to the face display.";
  });
  stop.addEventListener("click", () => runAction(() => stopCapture("Screen sharing stopped.")));
  window.addEventListener("pagehide", () => releaseConnection(connection, "USB disconnected."));
  get("Controls").hidden = false;
  refreshControls();
}

if (typeof document !== "undefined") setupScreenStream();
