// node --test test/screen_serial.mjs
import assert from "node:assert/strict";
import test from "node:test";
import { commands, encodeFrame, makePacket, ScreenSerial } from "../tools/screen-sharing/web/screen-serial.js";

class TestPort {
  opens = 0;
  closes = 0;
  writes = 0;
  signals = [];

  constructor(onWrite) {
    this.onWrite = onWrite;
  }

  async open({ baudRate, flowControl }) {
    assert.equal(baudRate, 921600);
    assert.equal(flowControl, "none");
    this.opens++;
    this.writes = 0;
    this.replaceReadable();
    this.writable = new WritableStream({
      write: bytes => this.onWrite(this, this.writes++, bytes)
    });
  }

  async setSignals(signals) {
    this.signals.push(signals);
  }

  replaceReadable(error) {
    const previous = this.source;
    this.readable = new ReadableStream({ start: source => { this.source = source; } });
    if (error) previous.error(error);
    else previous?.close();
  }

  reply(sequence, reply, version = 3) {
    const line = "\nPROTO-SCREEN " + version + " " + sequence + " " + reply + "\n";
    this.source.enqueue(new TextEncoder().encode(line + " ".repeat(64)));
  }

  async close() {
    this.closes++;
    this.source = null;
    this.readable = null;
    this.writable = null;
  }
}

test("waits for the board on one open port without changing reset signals", async () => {
  const port = new TestPort((port, sequence) => {
    if (sequence === 1) port.reply(sequence, "INFO 128 32");
  });
  const { serial, width, height } = await ScreenSerial.connect(port, () => assert.fail("unexpected disconnect"));
  assert.deepEqual([width, height], [128, 32]);
  assert.equal(port.opens, 1);
  assert.equal(port.closes, 0);
  assert.equal(port.writes, 2);
  assert.deepEqual(port.signals, []);
  await serial.close();
});

test("releases the port if the connection ends during startup", async () => {
  const port = new TestPort(port => port.source.close());
  await assert.rejects(ScreenSerial.connect(port), { name: "NetworkError", message: /USB serial port closed/ });
  assert.equal(port.opens, 1);
  assert.equal(port.closes, 1);
});

test("continues reading when the browser replaces a finished or errored stream", async () => {
  const port = new TestPort(async (port, sequence) => {
    port.replaceReadable();
    await new Promise(resolve => setTimeout(resolve, 0));
    port.replaceReadable(new DOMException("Framing error", "FramingError"));
    port.reply(sequence, "INFO 32 16");
  });
  const { serial, width, height } = await ScreenSerial.connect(port, () => assert.fail("unexpected disconnect"));
  assert.deepEqual([width, height], [32, 16]);
  assert.equal(port.opens, 1);
  await serial.close();
});

test("stops retrying when Web Serial keeps returning empty ended streams", async () => {
  const port = new TestPort(() => {});
  const open = port.open.bind(port);
  port.open = async options => {
    await open(options);
    let readable = port.readable;
    Object.defineProperty(port, "readable", {
      get: () => readable && new ReadableStream({ start: source => source.close() }),
      set: stream => { readable = stream; }
    });
  };
  const events = [];
  await assert.rejects(ScreenSerial.connect(port, undefined, message => events.push(message)), {
    name: "NetworkError",
    message: /receive stream keeps closing/
  });
  assert.equal(events.filter(message => message === "RX stream ended").length, 7);
  assert.ok(events.includes("Bytes received during handshake: 0"));
  assert.equal(port.opens, 1);
  assert.equal(port.closes, 1);
});

test("reports a stopped stream after the board is unplugged", async () => {
  const port = new TestPort((port, sequence) => port.reply(sequence, "INFO 128 32"));
  let reportDisconnect;
  const disconnected = new Promise(resolve => { reportDisconnect = resolve; });
  const { serial } = await ScreenSerial.connect(port, (serial, error) => reportDisconnect({ serial, error }));
  port.readable = null;
  port.source.close();
  const reported = await disconnected;
  assert.equal(reported.serial, serial);
  assert.equal(reported.error.name, "NetworkError");
  assert.equal(port.opens, 1);
  await serial.close();
});

test("sends frames and stop once each without waiting for replies", async () => {
  const packets = [];
  const port = new TestPort((port, sequence, bytes) => {
    if (sequence === 0) port.reply(sequence, "INFO 32 16");
    else packets.push(bytes);
  });
  const { serial } = await ScreenSerial.connect(port, () => assert.fail("unexpected disconnect"));
  const raw = new Uint8Array(32 * 16 * 3 / 2);
  const rle = Uint8Array.of(255, 0xab, 0xc0, 255, 0xab, 0xc0, 2, 0xab, 0xc0);
  await serial.sendFrame(commands.raw, raw);
  await serial.sendFrame(commands.rle, rle);
  await serial.sendStop();
  assert.deepEqual(packets, [
    makePacket(commands.raw, 1, raw),
    makePacket(commands.rle, 2, rle),
    makePacket(commands.stop, 3, new Uint8Array(0))
  ]);
  assert.equal(port.writes, 4);
  assert.equal(port.opens, 1);
  await serial.close(true);
});

test("traces the exact bytes written and received during the handshake", async () => {
  const sent = [];
  const received = [
    new Uint8Array([0, 0xff, 10]),
    new TextEncoder().encode("PROTO-SCREEN 3 0 INFO 32 16\n")
  ];
  const port = new TestPort((port, sequence, bytes) => {
    sent.push(bytes);
    for (const chunk of received) port.source.enqueue(chunk);
  });
  const events = [];
  const { serial } = await ScreenSerial.connect(port, undefined, (message, bytes) => events.push({ message, bytes }));
  await serial.close();

  assert.deepEqual(events.filter(event => event.message.startsWith("TX")).map(event => event.bytes), sent);
  assert.deepEqual(events.filter(event => event.message === "RX").map(event => event.bytes), received);
  assert.ok(events.some(event => event.message === "Reply matched: PROTO-SCREEN 3 0 INFO 32 16"));
  assert.ok(events.some(event => event.message === "Serial port closed"));
});

test("rejects a reply for the previous protocol version", async () => {
  const port = new TestPort((port, sequence) => port.reply(sequence, "INFO 128 32", 2));
  await assert.rejects(ScreenSerial.connect(port), /different USB protocol versions/);
  assert.equal(port.closes, 1);
});

test("packs two RGB444 pixels into three bytes and pads an odd last pixel", () => {
  const rgba = new Uint8Array([0x1f, 0x2d, 0x3c, 255, 0xaa, 0xbb, 0xcc, 255, 0xd4, 0xee, 0xf5, 255]);
  assert.deepEqual(encodeFrame(rgba), {
    command: commands.raw,
    bytes: Uint8Array.of(0x12, 0x3a, 0xbc, 0xde, 0xf0)
  });
});

test("RGB444 run lengths preserve adjacent shades and split runs at 255 pixels", () => {
  const rgba = new Uint8Array(263 * 4);
  for (let i = 0; i < 263; i++) rgba.set([i < 260 ? 0xa0 : 0xb0, 0x20, 0xc0, 255], i * 4);
  assert.deepEqual(encodeFrame(rgba), {
    command: commands.rle,
    bytes: Uint8Array.of(255, 0xa2, 0xc0, 5, 0xa2, 0xc0, 3, 0xb2, 0xc0)
  });
});
