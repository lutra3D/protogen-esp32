# Protogen firmware

Project is firmware for **ESP32-based Protogens**. It is intended to be modular and extensible, and can be controlled over a **Web UI**, **Bluetooth remote**, or **REST API**.

![Electronics photo](/images/protogen-insides.png)
![UI screenshots](/images/UI.png)

## 🖥️ What the UI provides

The built-in web interface (served from `data/`) gives a quick control surface for:

- 🎭 switching the active emotion/animation,
- 🎨 configuring complex emotions that combine face-display animation with ear LED color/gradient profiles,
- 💡 adjusting ear LED brightness,
- 🌬️ controlling fan speed,
- 📊 viewing basic device status and diagnostics,
- 📁 managing files/emotion assets without reflashing firmware.

The same functionality is also exposed by HTTP endpoints for automation and external apps.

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
   pio device monitor -b 115200
   ```
6. Connect to the AP and open `http://192.168.4.1`.

## Face animations

Flash both firmware and LittleFS when upgrading. Back up settings and custom files first because `uploadfs` replaces the filesystem. Re-upload custom GIFs using the same base names. When loading existing settings, the firmware maps saved `.gif` paths to `.anim`.

Choose a GIF in File Manager. The browser uses the bundled [omggif 1.0.10](https://github.com/deanm/omggif) decoder offline and uploads a composited `.anim` file to `/anims/`. Use the dimensions of your combined panels. Frames are drawn from the top left without scaling, with transparent pixels mapped to black. Detailed images can take more flash space than the original GIF.

To regenerate the bundled files, run `node tools/convert.cjs animations/*.gif` from the repository root. Direct API clients should send converted `.anim` files to `/file`. The firmware validates the temporary file before replacing an animation.

The [PAN1 format](docs/animation-format.md) starts with ASCII `PAN1`, then unsigned little-endian 16-bit width, height and frame count. Each frame has a 16-bit delay in centiseconds (zero defaults to 100 ms), followed by runs of one count byte and a little-endian RGB565 color. Runs can cross rows and must fill exactly one canvas. The player loops by rewinding the open file and uses a 128-byte read buffer.

## 🗺️ Project layout

| Path | Purpose |
| --- | --- |
| `src/` | Firmware modules (controllers, endpoints, models, capabilities). |
| `docs/` | Hardware configuration guides for displays and fans. |
| `data/` | Static web assets and animation files copied to LittleFS. |
| `test/http-files/` | HTTP request collections for manual endpoint testing. |
| `platformio.ini` | Board/env config and dependencies. |
