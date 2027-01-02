const protocolVersion = 3;
const baudRate = 921600;
export const commands = { info: 1, raw: 2, rle: 3, stop: 4 };
const commandNames = ["", "INFO", "RAW FRAME", "RLE FRAME", "STOP"];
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

function packRgb444(colors, bytes) {
  for (let i = 0, offset = 0; i < colors.length; i += 2, offset += 3) {
    const first = colors[i];
    const second = colors[i + 1] ?? 0;
    bytes[offset] = first >> 4;
    bytes[offset + 1] = ((first & 15) << 4) | (second >> 8);
    if (i + 1 < colors.length) bytes[offset + 2] = second & 255;
  }
  return { command: commands.raw, bytes };
}

export function encodeFrame(rgba) {
  const colors = new Uint16Array(rgba.length / 4);
  for (let i = 0, j = 0; i < colors.length; i++, j += 4) {
    colors[i] = ((rgba[j] & 0xf0) << 4) | (rgba[j + 1] & 0xf0) | (rgba[j + 2] >> 4);
  }
  const bytes = new Uint8Array(Math.ceil(colors.length * 1.5));
  let length = 0;
  for (let i = 0; i < colors.length;) {
    const color = colors[i];
    let count = 1;
    while (count < 255 && colors[i + count] === color) count++;
    if (length + 3 >= bytes.length) return packRgb444(colors, bytes);
    bytes[length++] = count;
    bytes[length++] = color >> 4;
    bytes[length++] = (color & 15) << 4;
    i += count;
  }
  return { command: commands.rle, bytes: bytes.subarray(0, length) };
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
    const match = /^PROTO-SCREEN (\d+) (\d+) (INFO|ERROR)(?: (\d+) (\d+))?$/.exec(line.trim());
    if (!match) return;
    if (!pending || Number(match[2]) !== pending.sequence) {
      this.trace("Ignored reply for another request: " + match[0]);
      return;
    }
    this.trace("Reply matched: " + match[0]);
    if (Number(match[1]) !== protocolVersion) {
      pending.reject(new Error("The board and dashboard use different USB protocol versions."));
    } else if (match[3] === "INFO" && +match[4] > 0 && +match[5] > 0) {
      pending.resolve({ width: Number(match[4]), height: Number(match[5]) });
    } else {
      pending.reject(new Error("The board rejected the USB request."));
    }
  }

  async writePacket(command, sequence, packet) {
    if (this.readError) throw this.readError;
    if (this.closing) throw portClosed();
    const label = commandNames[command] + " #" + sequence;
    this.trace("TX " + label, packet);
    try {
      await this.writer.write(packet);
      this.trace("Serial write completed for " + label);
    } catch (error) {
      this.trace("Serial write failed for " + label + ": " + error.message);
      throw error;
    }
  }

  async requestDisplaySize() {
    const sequence = this.sequence++ & 255;
    const packet = makePacket(commands.info, sequence, new Uint8Array(0));
    const timeout = 1200;
    let timer;
    const reply = new Promise((resolve, reject) => {
      this.pending = { sequence, resolve, reject };
      timer = setTimeout(() => {
        this.trace("Timeout waiting for INFO #" + sequence + " after " + timeout + " ms");
        reject(new DOMException("The board did not reply.", "TimeoutError"));
      }, timeout);
    });
    try {
      const [, result] = await Promise.all([this.writePacket(commands.info, sequence, packet), reply]);
      return result;
    } finally {
      clearTimeout(timer);
      this.pending = null;
    }
  }

  async sendFrame(command, payload) {
    const sequence = this.sequence++ & 255;
    const packet = makePacket(command, sequence, payload);
    const started = performance.now();
    await this.writePacket(command, sequence, packet);
    // Web Serial can accept a write before the UART has transmitted it.
    // Pace frames by their 8N1 wire time to keep the host queue from growing.
    const delay = packet.length * 10_000 / baudRate - (performance.now() - started);
    if (delay > 0) await new Promise(resolve => setTimeout(resolve, Math.ceil(delay)));
  }

  async sendStop() {
    const sequence = this.sequence++ & 255;
    await this.writePacket(commands.stop, sequence, makePacket(commands.stop, sequence, new Uint8Array(0)));
  }

  async getDisplaySize() {
    // Some USB-to-serial adapters reset the board when the port opens.
    for (let attempt = 0; attempt < 5; attempt++) {
      try {
        return await this.requestDisplaySize();
      } catch (error) {
        if (error.name !== "TimeoutError" || this.readError) throw error;
      }
    }
    throw new Error("No response from the board. Select its USB serial port and check that experimental screen-streaming firmware is installed.");
  }

  async close(drain = false) {
    this.closing = true;
    this.pending?.reject(new Error("USB connection closed."));
    const writing = drain ? this.writer.close() : this.writer.abort();
    await Promise.allSettled([this.reader?.cancel(), writing, this.reading]);
    this.writer.releaseLock();
    await this.port.close();
    this.trace("Serial port closed");
  }
}
