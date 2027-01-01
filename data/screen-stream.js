const protocolVersion = 1;
const baudRate = 460800;
const commands = { info: 1, raw: 2, rle: 3, stop: 4 };
const commandNames = ["", "INFO", "RAW FRAME", "RLE FRAME", "STOP"];
const frameInterval = 1000 / 15;
const receiveRetryDelays = [0, 50, 100, 200, 400, 800];

function portClosed() {
  return new DOMException("The USB serial port closed. Reconnect the board and select its serial port again.", "NetworkError");
}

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

export class ScreenSerial {
  static async connect(port, onDisconnect, trace = () => {}) {
    const { usbVendorId, usbProductId } = port.getInfo?.() ?? {};
    const usbId = usbVendorId !== undefined && usbProductId !== undefined
      ? " (USB " + [usbVendorId, usbProductId].map(id => id.toString(16).padStart(4, "0")).join(":") + ")" : "";
    trace("Opening serial port" + usbId + " at " + baudRate + " baud, 8N1, no flow control");
    // DTR and RTS can drive the ESP32 auto-reset circuit. Let the OS manage them
    // and retry the handshake on this open port if the board is still booting.
    let opened = false;
    let serial;
    try {
      await port.open({ baudRate, bufferSize: 65536, flowControl: "none" });
      opened = true;
      trace("Serial port opened");
      serial = new ScreenSerial(port, trace);
      const displaySize = await serial.getDisplaySize();
      if (serial.readError) throw serial.readError;
      serial.onDisconnect = onDisconnect;
      return { serial, ...displaySize };
    } catch (error) {
      trace((opened ? "Handshake failed" : "Could not open serial port") + ": " + error.message);
      if (serial) {
        trace("Bytes received during handshake: " + serial.receivedBytes);
        await serial.close().catch(() => {});
      } else if (opened) {
        await port.close().catch(() => {});
      }
      throw error;
    }
  }

  constructor(port, trace) {
    this.port = port;
    this.trace = trace;
    const writable = port.writable;
    if (!writable) throw portClosed();
    this.writer = writable.getWriter();
    this.reader = null;
    this.receivedBytes = 0;
    this.sequence = 0;
    this.pending = null;
    this.closing = false;
    this.reading = this.readReplies().catch(error => {
      this.readError = error;
      this.pending?.reject(error);
      if (!this.closing) this.onDisconnect?.(this, error);
    });
  }

  async readReplies() {
    let previous;
    let readError;
    let emptyStreams = 0;
    // Web Serial can supply a replacement stream after a framing error or break.
    while (!this.closing) {
      const readable = this.port.readable;
      if (!readable || readable === previous) throw readError ?? portClosed();
      previous = readable;
      const receivedBefore = this.receivedBytes;
      const reader = readable.getReader();
      this.reader = reader;
      try {
        await this.readStream(reader);
        readError = undefined;
      } catch (error) {
        readError = error;
        this.trace("RX stream error: " + error.name + ": " + error.message);
      } finally {
        this.reader = null;
        reader.releaseLock();
      }

      if (this.closing) return;
      if (this.receivedBytes !== receivedBefore) {
        emptyStreams = 0;
        continue;
      }

      // A broken browser or driver can hand back another already-ended stream.
      const delay = receiveRetryDelays[emptyStreams++];
      if (delay === undefined) {
        throw new DOMException(
          "The USB receive stream keeps closing without delivering data. Update Chrome or Edge and check the USB serial driver.",
          "NetworkError");
      }
      if (delay) await new Promise(resolve => setTimeout(resolve, delay));
    }
  }

  async readStream(reader) {
    const decoder = new TextDecoder();
    let line = "";
    while (!this.closing) {
      const { value, done } = await reader.read();
      if (done) {
        if (!this.closing) this.trace("RX stream ended");
        return;
      }
      this.receivedBytes += value.length;
      this.trace("RX", value);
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
    if (!match) return;
    if (!pending || Number(match[2]) !== pending.sequence) {
      this.trace("Ignored reply for another request: " + match[0]);
      return;
    }
    this.trace("Reply matched: " + match[0]);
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
    if (this.closing) throw portClosed();
    const sequence = this.sequence++ & 255;
    const packet = makePacket(command, sequence, payload);
    const label = commandNames[command] + " #" + sequence;
    let timer;
    const reply = new Promise((resolve, reject) => {
      this.pending = { command, sequence, resolve, reject };
      timer = setTimeout(() => {
        this.trace("Timeout waiting for " + label + " after " + timeout + " ms");
        reject(new DOMException("The board did not reply.", "TimeoutError"));
      }, timeout);
    });
    try {
      this.trace("TX " + label, packet);
      const writing = this.writer.write(packet).then(
        () => this.trace("Serial write completed for " + label),
        error => {
          this.trace("Serial write failed for " + label + ": " + error.message);
          throw error;
        });
      const [, result] = await Promise.all([writing, reply]);
      return result;
    } finally {
      clearTimeout(timer);
      this.pending = null;
    }
  }

  async sendFrame(command, payload) {
    try {
      await this.request(command, payload);
    } catch (error) {
      if (error.name !== "TimeoutError" || this.closing) throw error;
      await this.request(command, payload);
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
    await Promise.allSettled([this.reader?.cancel(), this.writer.abort(), this.reading]);
    this.writer.releaseLock();
    await this.port.close();
    this.trace("Serial port closed");
  }
}

function formatTraffic(bytes) {
  const lines = [];
  for (let offset = 0; offset < bytes.length; offset += 16) {
    const chunk = bytes.subarray(offset, offset + 16);
    const hex = Array.from(chunk, byte => byte.toString(16).padStart(2, "0")).join(" ");
    const ascii = Array.from(chunk, byte => byte >= 32 && byte < 127 ? String.fromCharCode(byte) : ".").join("");
    lines.push("  " + offset.toString(16).padStart(4, "0") + "  " + hex.padEnd(47) + "  |" + ascii + "|");
  }
  return lines.join("\n") + "\n";
}

function setupUsbTrace(get) {
  const enabled = get("TraceEnabled");
  const output = get("TraceOutput");
  const copy = get("TraceCopy");
  const clear = get("TraceClear");
  const status = get("TraceStatus");
  const limit = 2 * 1024 * 1024;
  let started;
  let rendered = 0;
  let size = 0;
  let timer;
  const entries = [];

  function render() {
    clearTimeout(timer);
    timer = undefined;
    const following = output.scrollTop + output.clientHeight >= output.scrollHeight - 20;
    output.value += entries.slice(rendered).join("");
    rendered = entries.length;
    copy.disabled = clear.disabled = !rendered;
    if (following) output.scrollTop = output.scrollHeight;
  }

  function record(message, bytes) {
    if (!enabled.checked) return;
    const now = performance.now();
    started ??= now;
    const timestamp = "[" + ((now - started) / 1000).toFixed(3) + "s] ";
    const entry = timestamp + message + (bytes ? " (" + bytes.length + " bytes)\n" + formatTraffic(bytes) : "\n");
    if (size + entry.length > limit) {
      entries.push(timestamp + "Recording stopped at the 2 MiB limit.\n");
      enabled.checked = false;
      enabled.disabled = true;
      status.textContent = "Log limit reached. Copy the log, then clear it to start a new recording.";
    } else {
      entries.push(entry);
      size += entry.length;
    }
    timer ??= setTimeout(render, 100);
  }

  copy.addEventListener("click", async () => {
    render();
    try {
      await navigator.clipboard.writeText(output.value);
      status.textContent = "USB log copied.";
    } catch (error) {
      output.focus();
      output.select();
      status.textContent = "Log selected. Use your keyboard shortcut to copy it.";
    }
  });
  clear.addEventListener("click", () => {
    entries.length = 0;
    rendered = size = 0;
    started = undefined;
    output.value = "";
    status.textContent = "";
    enabled.disabled = false;
    render();
  });
  get("Trace").hidden = false;
  return record;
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
  const recordTraffic = setupUsbTrace(get);

  let connection = null;
  let capture = null;
  let busy = false;
  let closingConnection = false;
  let streaming = false;
  let timer;
  let inFlight;
  let drag;
  let crop = { x: 0, y: 0, width: 1, height: 1 };
  const clamp = (value, min, max) => Math.min(Math.max(value, min), max);

  function refreshControls() {
    connect.disabled = Boolean(connection) || busy || closingConnection;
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
    closingConnection = true;
    connection = null;
    status.textContent = message;
    clearCapture();
    await serial.close().catch(() => {});
    closingConnection = false;
    refreshControls();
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
          inFlight = serial.sendFrame(frame.command, frame.bytes);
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
    let port;
    try {
      port = await navigator.serial.requestPort();
    } catch (error) {
      if (error.name === "NotFoundError") return;
      throw error;
    }
    status.textContent = "Connecting to the board…";
    const { serial, width, height } = await ScreenSerial.connect(port,
      (closedSerial, error) => releaseConnection(closedSerial, error.message), recordTraffic);
    connection = serial;
    if (serial.readError) {
      await releaseConnection(serial, serial.readError.message);
      return;
    }
    output.width = width;
    output.height = height;
    get("Dimensions").textContent = width + " × " + height;
    status.textContent = "USB connected. Choose a screen, window or tab.";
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
