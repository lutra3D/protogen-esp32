// node --test test/screen_framing.mjs
import assert from "node:assert/strict";
import test from "node:test";
import {
  cropFromDrag, fitCropRatio, framePlacement, updateCropField, wholeSource
} from "../tools/screen-sharing/web/framing.js";

test("width and height use the selected axis and center the other axis", () => {
  assert.deepEqual(framePlacement("width", 400, 200, 128, 32).target,
    { x: 0, y: -16, width: 128, height: 64 });
  assert.deepEqual(framePlacement("height", 400, 200, 128, 32).target,
    { x: 32, y: 0, width: 64, height: 32 });
  assert.deepEqual(framePlacement("width", 800, 100, 128, 32).target,
    { x: 0, y: 8, width: 128, height: 16 });
  assert.deepEqual(framePlacement("height", 800, 100, 128, 32).target,
    { x: -64, y: 0, width: 256, height: 32 });
});

test("matches the drawn cutout to the 128 × 32 aspect ratio in source pixels", () => {
  const sourceWidth = 400;
  const sourceHeight = 200;
  const ratio = 4 * sourceHeight / sourceWidth;
  for (const point of [{ x: 0, y: 0 }, { x: 1, y: 0 }, { x: 0, y: 1 }, { x: 1, y: 1 }]) {
    const crop = cropFromDrag({ x: 0.6, y: 0.6 }, point, ratio);
    assert.ok(crop.x >= 0 && crop.y >= 0 && crop.x + crop.width <= 1 && crop.y + crop.height <= 1);
    const { source, target } = framePlacement("crop", sourceWidth, sourceHeight, 128, 32, crop);
    assert.equal(source.width / source.height, 4);
    assert.deepEqual(target, { x: 0, y: 0, width: 128, height: 32 });
  }
});

test("centers a locked cutout and keeps its ratio when fields are edited", () => {
  const ratio = 2;
  const centered = fitCropRatio(wholeSource, ratio);
  assert.deepEqual(centered, { x: 0, y: 0.25, width: 1, height: 0.5 });
  const resized = updateCropField(centered, "height", 0.25, ratio);
  assert.deepEqual(resized, { x: 0, y: 0.25, width: 0.5, height: 0.25 });
  assert.deepEqual(updateCropField(resized, "x", 0.8, ratio),
    { x: 0.5, y: 0.25, width: 0.5, height: 0.25 });
});

test("an unlocked cutout keeps the area selected by the user", () => {
  const crop = cropFromDrag({ x: 0.625, y: 0.75 }, { x: 0.125, y: 0.25 }, 0);
  assert.deepEqual(crop, { x: 0.125, y: 0.25, width: 0.5, height: 0.5 });
  assert.deepEqual(framePlacement("crop", 400, 200, 128, 32, crop), {
    source: { x: 50, y: 50, width: 200, height: 100 },
    target: { x: 32, y: 0, width: 64, height: 32 }
  });
});
