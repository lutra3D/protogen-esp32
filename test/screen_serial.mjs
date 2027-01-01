// node --test test/screen_serial.mjs
import assert from "node:assert/strict";
import test from "node:test";
import { ScreenSerial } from "../data/screen-stream.js";

class TestPort {
  opens = 0;
  closes = 0;
  writes = 0;
  signals = [];

  constructor(onWrite) {
    this.onWrite = onWrite;
  }

  async open({ baudRate }) {
    assert.equal(baudRate, 460800);
    this.opens++;
    this.writes = 0;
    this.replaceReadable();
    this.writable = new WritableStream({
      write: () => this.onWrite(this, this.writes++)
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

  reply(sequence, reply) {
    this.source.enqueue(new TextEncoder().encode("\nPROTO-SCREEN 1 " + sequence + " " + reply + "\n"));
  }

  async close() {
    this.closes++;
    this.source = null;
    this.readable = null;
    this.writable = null;
  }
}

test("reopens the selected port if its read stream ends at startup", async () => {
  const port = new TestPort((port, sequence) => {
    if (port.opens === 1) port.source.close();
    else port.reply(sequence, "INFO 128 32");
  });
  const { serial, width, height } = await ScreenSerial.connect(port, () => assert.fail("unexpected disconnect"));
  assert.deepEqual([width, height], [128, 32]);
  assert.equal(port.opens, 2);
  assert.equal(port.closes, 1);
  assert.deepEqual(port.signals, Array(2).fill({ dataTerminalReady: false, requestToSend: false }));
  await serial.close();
});

test("releases the port if every startup attempt ends", async () => {
  const port = new TestPort(port => port.source.close());
  await assert.rejects(ScreenSerial.connect(port), { name: "NetworkError", message: /USB serial port closed/ });
  assert.equal(port.opens, 3);
  assert.equal(port.closes, 3);
});

test("continues reading when the browser replaces a finished or errored stream", async () => {
  const port = new TestPort(async (port, sequence) => {
    port.replaceReadable();
    await new Promise(resolve => setTimeout(resolve, 0));
    port.replaceReadable(new DOMException("Framing error", "FramingError"));
    port.reply(sequence, "INFO 32 16");
  });
  // Some adapters do not support modem control signals.
  port.setSignals = async () => { throw new DOMException("Unsupported", "NetworkError"); };
  const { serial, width, height } = await ScreenSerial.connect(port, () => assert.fail("unexpected disconnect"));
  assert.deepEqual([width, height], [32, 16]);
  assert.equal(port.opens, 1);
  await serial.close();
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

test("retries a frame when a read error drops its acknowledgment", async () => {
  const port = new TestPort((port, sequence) => {
    if (sequence === 0) port.reply(sequence, "INFO 32 16");
    else if (sequence === 1) port.replaceReadable(new DOMException("Framing error", "FramingError"));
    else port.reply(sequence, "OK");
  });
  const { serial } = await ScreenSerial.connect(port, () => assert.fail("unexpected disconnect"));
  await serial.sendFrame(2, new Uint8Array(32 * 16));
  assert.equal(port.writes, 3);
  assert.equal(port.opens, 1);
  await serial.close();
});
