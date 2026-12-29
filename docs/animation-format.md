# PAN1 animation file format (`.anim`)

PAN1 stores a sequence of complete RGB565 frames. Each player reads runs of
identical pixels from LittleFS through a 128-byte buffer. The face draws each
run to its display driver. The ears use a four-byte lookup entry per LED in
one panel of each output and write directly to the NeoPixel buffer. Both
displays play without allocating a separate frame buffer.

## Creating files

Choose a GIF in File Manager to convert it in the browser before upload.
For offline conversion, run this command from the repository root.

```sh
node tools/convert.cjs animations/*.gif
```

The command writes `.anim` files to `data/anims/`, replacing files with matching
base names. Both paths use the same [encoder](../data/animation.js). It
composites GIF frames, maps uncovered pixels to black and discards alpha.
For the face, use the combined dimensions of your panels. Playback starts at
the top left at the original size. For the ears, each panel samples the full
image using nearest-neighbor sampling across that panel's LED coordinates.

## Binary layout

All integers are unsigned. Multibyte values use little-endian byte order.
The file contains a 10-byte header followed immediately by the declared frames.

| Byte offset | Size | Field | Accepted values |
| --- | --- | --- | --- |
| 0 | 4 bytes | Signature | ASCII `PAN1` (hex `50 41 4E 31`) |
| 4 | 2 bytes | Width | 1–320 pixels |
| 6 | 2 bytes | Height | 1–128 pixels |
| 8 | 2 bytes | Frame count | 1–65,535 |

### Frames and timing

Each frame begins with a 2-byte delay in centiseconds. Multiply by 10 to
obtain milliseconds. A stored delay of zero selects the 100 ms default.
The [player](../src/Graphics/AnimationPlayer.hpp) rewinds the file
after the last frame and loops indefinitely. PAN1 has no loop-count field.

### Pixel runs

After the delay, read consecutive 3-byte runs.

| Offset within run | Size | Field |
| --- | --- | --- |
| 0 | 1 byte | Number of consecutive pixels, 1–255 |
| 1 | 2 bytes | RGB565 color, low byte first |

RGB565 uses bits 15–11 for red, 10–5 for green and 4–0 for blue.
For example, pure red is `0xF800`, stored as `00 F8`.

Start each frame at the top left, moving right across each row and then down.
Runs can cross row boundaries. Split runs longer than 255 pixels into multiple
records. The frame ends when the counts total exactly `width × height`.
There is no terminator or padding. The next byte begins the next delay, or
the file ends if this was the last frame.

The [stream reader](../src/Graphics/AnimationStream.hpp) rejects invalid
headers, zero-length runs, runs that exceed the remaining canvas, truncated
records and extra bytes after the final frame.

## Worked example

This complete 21-byte file displays one 8 × 1 frame for 100 ms per loop.
The row contains three black pixels, four red pixels and one black pixel.

```text
50 41 4E 31 08 00 01 00 01 00
0A 00
03 00 00
04 00 F8
01 00 00
```

The first line is the header. The second line sets the delay to 10 centiseconds.
The last three lines encode the runs. Their counts add up to eight, so the
frame ends exactly at the end of the file.

## Storage cost

File size in bytes is `10 + 2 × frame count + 3 × total run count`.
A solid 128 × 32 frame needs 17 runs, or 51 bytes of pixel data. If every
adjacent pixel differs, the same canvas needs 4,096 runs, or 12,288 bytes.
Detailed animations can therefore occupy more flash than the original GIF.
