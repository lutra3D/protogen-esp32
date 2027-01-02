import { encodeFrame, ScreenSerial } from "./screen-serial.js";
import { cropFromDrag, fitCropRatio, framePlacement, updateCropField, wholeSource } from "./framing.js";

const frameInterval = 1000 / 15;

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
    status.textContent = "Start Screen Sharing with the launcher to open it on localhost.";
    return;
  }
  if (!navigator.serial || !navigator.mediaDevices?.getDisplayMedia) {
    status.textContent = "Open this address in desktop Chrome or Edge to share a screen over USB.";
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
  const lockRatio = get("LockRatio");
  const fields = { x: get("CropX"), y: get("CropY"), width: get("CropWidth"), height: get("CropHeight") };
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
  let crop = wholeSource;
  const clamp = (value, min, max) => Math.min(Math.max(value, min), max);
  const cropRatio = () => lockRatio.checked && video.videoWidth ? 4 * video.videoHeight / video.videoWidth : 0;

  function refreshControls() {
    connect.disabled = Boolean(connection) || busy || closingConnection;
    disconnect.disabled = !connection || busy;
    choose.disabled = !connection || Boolean(capture) || busy;
    start.disabled = !capture || streaming || busy;
    stop.disabled = !capture || busy;
    stop.textContent = streaming ? "Stop streaming" : "Stop sharing";
    preview.hidden = !capture;
    get("Empty").hidden = Boolean(capture);
  }

  function updateCrop() {
    const isCrop = fit.value === "crop";
    source.classList.toggle("is-cropping", isCrop);
    overlay.hidden = cropControls.hidden = !isCrop;
    Object.assign(overlay.style, {
      left: crop.x * 100 + "%",
      top: crop.y * 100 + "%",
      width: crop.width * 100 + "%",
      height: crop.height * 100 + "%"
    });
    for (const [key, field] of Object.entries(fields)) {
      field.value = Math.round(crop[key] * 1000) / 10;
    }
  }

  function applyCropRatio() {
    const ratio = cropRatio();
    if (ratio) crop = fitCropRatio(crop, ratio);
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
  lockRatio.addEventListener("change", applyCropRatio);
  video.addEventListener("resize", applyCropRatio);
  get("ResetCrop").addEventListener("click", () => {
    crop = wholeSource;
    applyCropRatio();
  });
  for (const [key, field] of Object.entries(fields)) {
    field.addEventListener("change", () => {
      if (Number.isFinite(field.valueAsNumber)) {
        crop = updateCropField(crop, key, field.valueAsNumber / 100, cropRatio());
      }
      updateCrop();
    });
  }
  source.addEventListener("pointerdown", event => {
    if (fit.value !== "crop" || !event.isPrimary || event.button !== 0) return;
    drag = sourcePoint(event);
    source.setPointerCapture(event.pointerId);
  });
  function drawCrop(event) {
    if (!drag || !source.hasPointerCapture(event.pointerId)) return;
    const next = cropFromDrag(drag, sourcePoint(event), cropRatio());
    if (!next) return;
    crop = next;
    updateCrop();
  }
  source.addEventListener("pointermove", drawCrop);
  source.addEventListener("pointerup", drawCrop);
  source.addEventListener("lostpointercapture", () => { drag = null; });

  function drawOutput() {
    const { source: area, target } = framePlacement(fit.value,
      video.videoWidth, video.videoHeight, output.width, output.height, crop);
    context.fillStyle = "black";
    context.fillRect(0, 0, output.width, output.height);
    context.imageSmoothingQuality = "high";
    context.drawImage(video, area.x, area.y, area.width, area.height,
      target.x, target.y, target.width, target.height);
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

  async function releaseConnection(serial, message, drain = false) {
    if (!serial || serial !== connection) return;
    closingConnection = true;
    connection = null;
    status.textContent = message;
    clearCapture();
    await serial.close(drain).catch(() => {});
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
        if (serial === connection) await serial.sendStop();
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
    await releaseConnection(serial, "USB disconnected.", true);
  }));
  choose.addEventListener("click", () => runAction(async () => {
    const serial = connection;
    const stream = await navigator.mediaDevices.getDisplayMedia({ video: { frameRate: { ideal: 15 } }, audio: false });
    if (connection !== serial) {
      stream.getTracks().forEach(track => track.stop());
      return;
    }
    capture = stream;
    crop = wholeSource;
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
    fit.value = video.videoWidth / video.videoHeight > output.width / output.height ? "width" : "height";
    applyCropRatio();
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
  status.textContent = "Connect the ESP32 over USB to get started.";
  refreshControls();
}

if (typeof document !== "undefined") setupScreenStream();
