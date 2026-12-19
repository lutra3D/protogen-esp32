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

### 💡 Ear LED controls

- Read current ear state.
- Set brightness as percent or raw 0-255 value.

### 🌬️ Fan controls

Configure fans in `src/config.hpp`. Include each fan number in `FAN_LIST` in order, starting at 1. This example mixes two outputs on one EMC2302 with a local ESP32 fan. Check the chip address and free GPIOs against your board before use.

```cpp
#define FAN_LIST(X) X(1) X(2) X(3)

#define Fan1 I2C_PWM
#define Fan1_Name "Front"
#define Fan1_Address 0x2F

#define Fan2 ESP32_PWM
#define Fan2_Name "Side"
#define Fan2_Pin 16

#define Fan3 I2C_PWM
#define Fan3_Name "Rear"
#define Fan3_Address 0x2F
#define Fan3_Frequency 500
#define Fan3_DriveMode I2C_PUSH_PULL
```

The EMC2302-2-AIZL-TR has a fixed 7-bit I²C address of `0x2F`. The EMC2302-1 variant uses `0x2E`. Configure the 7-bit address used by Arduino Wire. The first fan at each address uses EMC2302 output 1 and the second uses output 2.

The firmware checks the EMC2302 chip ID and configures each output for non-inverted direct PWM. The default `FanN_DriveMode` is `I2C_OPEN_DRAIN`, which requires a suitable pull-up on the fan PWM signal. Use `I2C_PUSH_PULL` when the EMC2302 directly drives a MOSFET gate with a pull-down, as in a low-side switch for a two-wire fan. With push-pull, the high level is set by the EMC2302's supply. Supply the chip with 3.3 V, use pull-ups to 3.3 V on SDA and SCL, and share ground with the fan circuit. PWM1 and PWM2 carry control signals. See the [Microchip EMC230x datasheet](https://raw.githubusercontent.com/moffa90/python-emc2305/HEAD/docs/hardware/EMC2301-2-3-5-Data-Sheet-DS20006532A.pdf), sections 3–6.

EMC2302 fans default to 26 kHz. `FAN_PWM_FREQUENCY` sets the ESP32 default to 25000 Hz. Set `FanN_Frequency` in Hz to override the default for either driver. In the example, `Fan3_Frequency` sets Fan3 to a nominal 500 Hz by dividing its 26 kHz base by 52. Existing `X(n, frequency)` entries still work. If both settings are present, `FanN_Frequency` takes precedence. EMC2302 overrides must equal a supported nominal base (26000, 19531, 4882 or 2441 Hz) divided by an integer from 1 to 255. Unsupported requests fail compilation. ESP32 fans share an LEDC timer in pairs when their frequencies match. The compiler checks the listed fans for valid names, output pins, addresses and channel limits. Check GPIO conflicts with other peripherals separately.

HTTP indices start at zero. `GET /fan/1/` reads Fan2. Send `PUT /fan/1/` with form data `duty=128` for roughly 50% PWM duty. Values range from 0 to 255. The display, speed buttons and legacy `/fan` route use Fan1.

`settings.json` stores a `fans` array with one `{"dutyCycle": 128}` object per fan in configuration order. Missing or invalid entries use `FAN_DEFAULT_DUTY_CYCLE` from the firmware configuration. Older `fan` settings migrate to `fans` on the next save. Reordering fans also reassigns saved values.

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
| `FaceDisplay` | Renders animation files to a chained 64x32 HUB75 matrix setup. |
| `EarController` | Applies shared brightness and ear colors to the configured NeoPixel outputs. |
| `FanController` | Controls fan speed through PWM. |
| `TiltController` | Reads motion/tilt data over I2C. |
| `WebServerManager` | Serves the API and static web assets over Wi‑Fi AP mode. |
| `BLEController` | Exposes a BLE service/characteristic for remote commands. |
| `SettingsStorage` | Persists runtime-adjustable settings. |

See `src/main.cpp` for wiring and startup order.

### NeoPixel ear display configuration

Define `Display_1` through `Display_4` in `src/config.hpp`. Each numbered display uses one output GPIO and can drive one panel or a daisy chain of identical panels. For example, connect the first panel's data output to the second panel's data input to run two 80-LED circles from GPIO 33.

```cpp
#define Display_1 NEOPIXEL
#define Display_1_Name "Ears"
#define Display_1_Type FULL_CIRCLE
#define Display_1_CHAIN_LENGTH 2
#define Display_1_PIN 33
```

For panels wired to separate GPIOs, give each pin its own display number. Prefix each setting with that display's number, such as `Display_2_Leds` for the second output.

| Display type | Geometry |
| --- | --- |
| `HOLLOW_CIRCLE` | Define positive `Display_N_Leds` and `Display_N_Radius` values for the ring. |
| `FULL_CIRCLE` or `FULL_CIRCLE_80` | 80 LEDs arranged on a 10×10 grid with serpentine rows. |
| `MATRIX_SNAKE_16X16` | 256 LEDs in the same serpentine layout as the NeoPixel face panels. |

`Display_N_Name` defaults to the slot name and `Display_N_CHAIN_LENGTH` defaults to 1. The spelling `Display_N_CHAIN_LENGHT` also works. If both spellings are defined, `CHAIN_LENGTH` takes precedence. Choose a free output GPIO for each chain. Firmware builds warn about invalid settings and skip the affected output.

All panels use the existing ear brightness and emotion colors. A gradient repeats on each panel in a chain. The legacy `EAR_FULL_CIRCLE_MATRIX`, `EAR_RING_LED_COUNT`, `EAR_RING_RADIUS`, and `DATA_PIN_EARS` settings apply when no numbered display is configured.

## 🔌 Web/API endpoints

Base URL (default AP): `http://192.168.4.1`

| Method(s) | Endpoint | Purpose |
| --- | --- | --- |
| `GET` | `/heap` | Report current heap usage for diagnostics. |
| `GET` | `/gyro` | Report tilt/gyro data from the motion controller. |
| `GET` | `/emotions` | List available emotion definitions. |
| `GET` / `POST` / `PUT` / `DELETE` | `/emotion` | Read, create, update, or delete emotion definitions. |
| `PUT` | `/emotion/current` | Switch the active emotion. |
| `GET` / `PUT` | `/fan`, `/fan/{number}/` | Read or update fan duty cycle. |
| `GET` / `PUT` | `/ears` | Read or update ear LED state and brightness. |
| `GET` | `/capabilities` | List remote-triggerable capabilities. |
| `GET` | `/files` | List files stored on flash. |
| `GET` | `/files-info` | Show filesystem/partition usage. |
| `GET` / `POST` / `PUT` / `DELETE` | `/file` | Read, upload, edit/rename, or delete a file. |

Ready-to-run API samples are in `test/http-files/*.http`.

## 🛠️ Tools and dependencies

- Build: [PlatformIO](https://platformio.org/) (Arduino framework, `espressif32`).
- Core libs: `ESPAsyncWebServer`, `AsyncTCP`, `ElegantOTA`, `NimBLE-Arduino`, `ArduinoJson`, `ESP32-HUB75-MatrixPanel-DMA`, `AnimatedGIF`, `MPU6050_tockn`, `Adafruit_NeoPixel`, `Adafruit GFX`, `Adafruit SSD1306`, `esp32-sh1106-oled`.
- Exact versions/sources: `platformio.ini`.

## 🚀 Setup

1. Install PlatformIO (VS Code extension or CLI).
2. Clone and enter the repo:
   ```bash
   git clone <your-fork-or-repo-url>
   cd protogen-esp32
   ```
3. Optional: edit `WIFI_NAME` / `WIFI_PASS` in `src/main.cpp`.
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

## 🗺️ Project layout

| Path | Purpose |
| --- | --- |
| `src/` | Firmware modules (controllers, endpoints, models, capabilities). |
| `data/` | Static web assets and animation files copied to LittleFS. |
| `test/http-files/` | HTTP request collections for manual endpoint testing. |
| `platformio.ini` | Board/env config and dependencies. |
