// Scene transfer over the native Bluetooth bridge.
//
// The fake Tauri bridge records raw writes and answers with frames built by the
// real core codecs. The adapter and DriftClient are the same modules the
// application uses, so chunk ordering, progress and abort behaviour are
// exercised across the real transport boundary without a radio.
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";
import * as Core from "../../web/src/core/index.js";
import { NativeBluetoothAdapter } from "../../web/src/transport/native-bridge.js";
import { createFakeTauri } from "./support/fake-tauri.mjs";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");

async function loadSceneFixture(name) {
  return new Uint8Array(await readFile(
    path.join(root, "tests", "web", "fixtures", name)));
}

function helloFrame() {
  const payload = new DataView(new ArrayBuffer(12));
  payload.setUint16(0, Core.VERSION, true);
  payload.setUint16(2, Core.VERSION, true);
  payload.setUint16(4, 1, true);
  payload.setUint16(6, 0, true);
  payload.setUint16(8, 0, true);
  payload.setUint16(10, 200, true);
  return Core.encodeFrame(
    Core.OP.HELLO_REPLY,
    0,
    new Uint8Array(payload.buffer),
  );
}

async function connect(fixture, options = {}) {
  const fake = createFakeTauri({ sceneFixture: fixture, ...options });
  fake.Core = Core;
  fake.helloValue = helloFrame();
  const transport = new NativeBluetoothAdapter(fake.internals);
  const client = new Core.DriftClient(transport);
  const device = await transport.pickDevice();
  assert.ok(device, "the scan must return the fake instrument");
  await transport.connect(device);
  await transport.initialize();
  return { client, fake, transport };
}

function expectedOffsets(length) {
  const offsets = [];
  for (let offset = 0; offset < length; offset += 160) {
    offsets.push(offset);
  }
  return offsets;
}

test("scene export crosses the native bridge in ordered 160-byte chunks",
  async () => {
    const fixture = await loadSceneFixture("scene-a.bin");
    const { client, fake, transport } = await connect(fixture);
    try {
      assert.equal(transport.maxSceneChunk, 160);
      const progress = [];
      const bytes = await client.downloadScene({
        onProgress: (done, total) => progress.push({ done, total }),
      });

      assert.deepEqual(Array.from(bytes), Array.from(fixture));
      assert.deepEqual(fake.sceneDownloadOffsets, expectedOffsets(fixture.length),
        "the firmware must be asked for each offset in ascending 160-byte steps");
      assert.ok(progress.length > 1,
        "a multi-chunk export must report progress more than once");
      assert.deepEqual(progress.map((entry) => entry.done),
        expectedOffsets(fixture.length).map((offset) =>
          Math.min(offset + 160, fixture.length)));
      for (const entry of progress) {
        assert.equal(entry.total, fixture.length);
      }
    } finally {
      await transport.disconnect();
    }
  });

test("scene import crosses the native bridge in ordered 160-byte chunks",
  async () => {
    const fixture = await loadSceneFixture("scene-a.bin");
    const { client, fake, transport } = await connect(fixture);
    try {
      const progress = [];
      await client.uploadScene(fixture, {
        onProgress: (done, total) => progress.push({ done, total }),
      });

      assert.deepEqual(fake.sceneUploadOffsets, expectedOffsets(fixture.length),
        "every scene chunk must be written at the next 160-byte offset");
      assert.equal(fake.sceneUploadSizes.length, expectedOffsets(fixture.length).length);
      for (const size of fake.sceneUploadSizes.slice(0, -1)) {
        assert.equal(size, 160);
      }
      assert.equal(fake.sceneUploadSizes.at(-1), fixture.length % 160 || 160);
      assert.deepEqual(Array.from(fake.sceneApplied), Array.from(fixture),
        "the fake instrument must apply exactly the exported scene bytes");
      assert.equal(progress.length, fake.sceneUploadSizes.length);
      assert.equal(progress.at(-1).done, fixture.length);
      assert.equal(progress.at(-1).total, fixture.length);
      assert.equal(fake.sceneCommitCount, 1);
    } finally {
      await transport.disconnect();
    }
  });

test("a failed scene import sends one abort and stops cleanly", async () => {
  const fixture = await loadSceneFixture("scene-a.bin");
  const { client, fake, transport } = await connect(fixture, {
    failSceneChunkAt: 480,
  });
  try {
    await assert.rejects(client.uploadScene(fixture),
      /scene chunk arrived out of order/);

    assert.equal(fake.sceneAbortCount, 1,
      "one rejected chunk must produce exactly one abort");
    assert.equal(fake.sceneActive, false,
      "abort must end the transfer instead of leaving it active");
    assert.equal(fake.sceneCommitCount, 0,
      "a failed import must never commit partial scene data");
    assert.equal(fake.sceneApplied, null);
    assert.equal(fake.frames.at(-1).opcode, Core.OP.SCENE_ABORT,
      "no chunk may follow the abort");
    assert.deepEqual(fake.sceneUploadOffsets,
      expectedOffsets(fixture.length).slice(0, 4));
  } finally {
    await transport.disconnect();
  }
});
