// PAN1: little-endian uint16 width, height, frame count after the magic.
// Each frame starts with uint16 centiseconds, then (uint8 count, uint16 RGB565)
// runs in row-major order until the entire canvas is filled.
function encodeAnimation(bytes) {
  const gif = new GifReader(bytes);
  const {width, height} = gif;
  const frames = gif.numFrames();
  if (!width || !height || width > 320 || height > 128 || !frames || frames > 65535)
    throw new Error("Expected a GIF up to 320 × 128 and 65535 frames.");

  const output = [80, 65, 78, 49];
  function word(value) {
    output.push(value & 255, value >> 8);
  }
  word(width);
  word(height);
  word(frames);

  let pixels = new Uint8Array(width * height * 4);
  for (let i = 0; i < frames; ++i) {
    const frame = gif.frameInfo(i);
    const {x, y, disposal} = frame;
    if (!frame.width || !frame.height || x + frame.width > width || y + frame.height > height)
      throw new Error("Invalid GIF frame bounds.");
    const previous = disposal === 3 ? pixels.slice() : null;
    gif.decodeAndBlitFrameRGBA(i, pixels);
    word(frame.delay);

    let count = 0, color = 0;
    for (let p = 0; p < pixels.length; p += 4) {
      const next = ((pixels[p] & 248) << 8) | ((pixels[p+1] & 252) << 3) | (pixels[p+2] >> 3);
      if (count && (next !== color || count === 255)) {
        output.push(count);
        word(color);
        count = 0;
      }
      color = next;
      ++count;
    }
    output.push(count);
    word(color);

    if (previous) {
      pixels = previous;
    } else if (disposal === 2) {
      // Transparent background maps to unlit LEDs.
      for (let row = y; row < y + frame.height; ++row) {
        const start = (row * width + x) * 4;
        pixels.fill(0, start, start + frame.width * 4);
      }
    }
  }
  return Uint8Array.from(output);
}
