# Protogen firmware

Project is firmware for **ESP32-based Protogens**. It is intended to be modular and extensible, and can be controlled over a **Web UI**, **Bluetooth remote**, or **REST API**.

![Electronics photo](/images/protogen-insides.png)
![UI screenshots](/images/UI.png)

## 🖥️ What the UI provides

The built-in web interface (served from `data/`) gives a quick control surface for:

- 🎭 switching the active emotion/animation,
- 🎨 configuring emotions that combine a face animation with an ear color, gradient, or animation,
- 💡 adjusting ear LED brightness,
- 🌬️ controlling fan speed,
- 📊 viewing basic device status and diagnostics,
- 📁 managing files/emotion assets without reflashing firmware.

The controls for emotions, hardware, and files are also exposed by HTTP endpoints for automation and external apps.

The standalone [Screen Sharing app](#usb-screen-streaming) streams a screen, window, or browser tab to the face display over USB.

## ✨ Capabilities

### 🎭 Emotion playback and management

- Load and play animation files from LittleFS.
- Query and set the active emotion.
- Create/update/delete emotion definitions (including ear color/gradient metadata).

### 🖥️ Face and ear displays

- **Face:** Play animations on chained HUB75 RGB panels or a pair of 16×16 serpentine NeoPixel matrices.
- **Ears:** Apply shared brightness and emotion colors or gradients to NeoPixel rings, 80-LED full circles, or 16×16 serpentine matrices. Each of up to four outputs can drive one panel or a chain of identical panels.

[Display configuration](docs/display-configuration.md)

### 🌬️ Fan controls

Control up to four fans independently using ESP32 PWM pins, EMC2302 I²C outputs, or a mix of both. Each fan can have its own PWM frequency and minimum duty. The web UI and HTTP API control each fan individually. Bluetooth speed buttons control the first fan.

[Fan configuration](docs/fan-configuration.md)

### 📁 File management

- Upload animation files.
- List files on flash storage.
- View partition usage.
- Read/edit/rename/delete files.

### 🩺 System and diagnostics

- Heap usage endpoint.
- Gyro/tilt endpoint.
- Static content hosting from `data/`.

### 📡 BLE remote control

- Query available emotions/capabilities.
- Switch emotion.
- Trigger named capabilities (brightness up/down, fan speed up/down).

## 🧱 Hardware/firmware architecture

The firmware composes several controllers and managers:

| Module | Responsibility |
| --- | --- |
| `FaceDisplay` | Renders animation files on HUB75 or NeoPixel face panels. |
| `EarController` | Applies shared brightness and ear colors to the configured NeoPixel outputs. |
| `FanController` | Controls fan speed through PWM. |
| `TiltController` | Reads motion/tilt data over I2C. |
| `WebServerManager` | Serves the API and static web assets over Wi‑Fi AP mode. |
| `BLEController` | Exposes a BLE service/characteristic for remote commands. |
| `SettingsStorage` | Persists runtime-adjustable settings. |

See `src/main.cpp` for wiring and startup order.

## 🔌 Web/API endpoints

Base URL (default AP): `http://192.168.4.1`

| Method(s) | Endpoint | Purpose |
| --- | --- | --- |
| `GET` | `/heap` | Report current heap usage for diagnostics. |
| `GET` | `/gyro` | Report tilt/gyro data from the motion controller. |
| `GET` | `/emotions` | List available emotion definitions. |
| `GET` / `POST` / `PUT` / `DELETE` | `/emotion` | Read, create, update, or delete emotion definitions. |
| `PUT` | `/emotion/current` | Switch the active emotion. |
| `GET` | `/fans` | List configured fans and their count. |
| `GET` / `PUT` | `/fan/{number}/` | Read or update an individual fan and return its state as JSON. |
| `GET` / `PUT` | `/ears` | Read or update ear LED state and brightness. |
| `GET` | `/capabilities` | List remote-triggerable capabilities. |
| `GET` | `/files` | List files stored on flash. |
| `GET` | `/files-info` | Show filesystem/partition usage. |
| `GET` / `POST` / `PUT` / `DELETE` | `/file` | Read, upload, edit/rename, or delete a file. |

Ready-to-run API samples are in `test/http-files/*.http`.

## 🛠️ Tools and dependencies

- Build: [PlatformIO](https://platformio.org/) (Arduino framework, `espressif32`).
- Core libs: `ESPAsyncWebServer`, `AsyncTCP`, `ElegantOTA`, `NimBLE-Arduino`, `ArduinoJson`, `ESP32-HUB75-MatrixPanel-DMA`, `MPU6050_tockn`, `Adafruit_NeoPixel`, `Adafruit GFX`, `Adafruit SSD1306`, `esp32-sh1106-oled`.
- Exact versions/sources: `platformio.ini`.

## 🚀 Setup

1. Install PlatformIO (VS Code extension or CLI).
2. Clone and enter the repo:
   ```bash
   git clone <your-fork-or-repo-url>
   cd protogen-esp32
   ```
3. Edit `src/config.hpp` for your hardware and optional Wi-Fi settings. See the [display guide](docs/display-configuration.md) and [fan guide](docs/fan-configuration.md).
4. Build + flash + filesystem:
   ```bash
   pio run
   pio run -t upload
   pio run -t uploadfs
   ```
5. Monitor serial output:
   ```bash
   pio device monitor -b 921600
   ```
6. Connect to the AP and open `http://192.168.4.1`.

## USB screen streaming

Flash the screen-streaming firmware, connect the ESP32 to the computer with a USB data cable, and close any serial monitor using that port. The app runs on the computer sharing its screen and requires Python 3 and desktop Chrome or Edge.

1. On Windows, double-click [Start Screen Sharing.cmd](tools/screen-sharing/Start%20Screen%20Sharing.cmd). On macOS, double-click [Start Screen Sharing.command](tools/screen-sharing/Start%20Screen%20Sharing.command). From any terminal with Python 3, run the launcher from the project root.

   ```bash
   python3 tools/screen-sharing/launch.py
   ```

   The launcher serves the app at `http://127.0.0.1:8765/` and opens Chrome or Edge when it finds one. Keep the launcher window open while sharing. If the browser does not open, use the address printed in the window.

2. Click **Connect USB** and select the board's serial port. Click **Choose screen** and pick a display, window, or browser tab.
3. Use the face display preview to choose the framing.
   - **Fit on display width** scales the source to the full display width and clips any vertical overflow at the center.
   - **Fit display height** scales the source to the full display height and clips any horizontal overflow at the center.
   - **Define custom cutout** lets you drag on the source preview or enter the area as percentages. Enable **Lock to 128 × 32 (4:1)** to constrain the selection.
4. Click **Start streaming**. **Stop streaming** ends screen sharing and returns the face to its current emotion. The face also returns to its emotion after 2.5 seconds without a valid frame.

The app preserves aspect ratio and sends 12-bit RGB444 frames at the configured panel dimensions. It packs two pixels into three bytes and uses run-length compression when it reduces the packet size. A detailed 128 × 32 frame takes 6,144 bytes before USB serial framing. Screen frames travel at 921600 baud.

This experimental stream uses protocol version 3. Use the firmware and Screen Sharing app from the same revision. The board replies to the initial display-size query. The app paces frame writes by their serial wire time and sends each frame once. The ESP32 starts rendering as soon as a complete valid frame is ready. It queues up to ten waiting frames and drops the oldest waiting frame when the queue is full. Ten full 128 × 32 frames can use about 60 KiB of heap for queued pixel data. The queue allocates payloads as needed and drops a frame if memory is unavailable. The stop command clears pending frames.

While streaming, the ear LEDs go blank and the OLED shows **Streaming...** in place of its live status. They resume their normal displays when sharing stops or the stream times out.

To diagnose a handshake timeout, open **USB communication log** and enable **Record USB traffic** before clicking **Connect USB**. The log shows the port settings, the exact transmitted and received bytes in hexadecimal and ASCII, and any timeouts. Use **Copy log** to share the result. For a connection-only trace, stop recording before sharing a screen.

If the log shows repeated **RX stream ended** entries and zero bytes received, close the uploader and any serial monitor. Older Chromium versions on Linux can misread an idle port after a tool such as pySerial leaves it configured with `VMIN=0`. Update Chrome or Edge, or run `stty -F /dev/ttyUSB0 min 1 time 0` before clicking **Connect USB**, substituting the board's actual serial device path. [Chromium serial fix](https://chromium-review.googlesource.com/c/chromium/src/+/8425442)

Some USB serial drivers can reset the board when opening the port. The app keeps the port open while it waits for the board to answer. If the board repeatedly resets on Linux, close the serial connection and run `stty -F /dev/ttyUSB0 -hupcl`, substituting the board's serial device path. [Espressif auto-reset documentation](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html#automatic-bootloader)

## Animations

Choose a GIF in File Manager. The browser converts it to a composited `.anim` file and uploads it to `/anims/`. Transparent pixels map to black. Detailed images can take more flash space than the original GIF. [Bundled omggif decoder](https://github.com/deanm/omggif)

In the emotion editor, choose the face animation under **Main display**. Under **Ear panels**, select **Animation** and choose an uploaded file. The firmware streams both animations from LittleFS. The face draws at the original size from the top left. Each ear panel samples the full image across its LED layout, and panels in a chain display the same frame.

To regenerate the bundled files, run `node tools/convert.cjs animations/*.gif` from the repository root. Direct API clients should send converted `.anim` files to `/file`. The firmware validates the temporary file before replacing an animation.

For `POST /emotion` or `PUT /emotion`, set `earColorMode` to `"animation"` and pass the file as `"earPicture": {"path": "/anims/happy.anim"}`. Keep the main display animation in the top-level `path` field. The device saves the picture's `width`, `height`, and `backupColor` with the emotion. The backup color is the average of the lit pixels in the first frame. The editor uses it for the emotion card header, and the ears use it if the file cannot be played.

## 🗺️ Project layout

| Path | Purpose |
| --- | --- |
| `src/` | Firmware modules (controllers, endpoints, models, capabilities). |
| `docs/` | Hardware configuration guides for displays and fans. |
| `data/` | Static web assets and animation files copied to LittleFS. |
| `test/http-files/` | HTTP request collections for manual endpoint testing. |
| `platformio.ini` | Board/env config and dependencies. |
