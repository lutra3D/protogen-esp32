# Display configuration

Select the face display and configure the ear outputs in [`src/config.hpp`](../src/config.hpp). The face plays the active emotion’s animation. The ears display the emotion’s solid color, gradient, or animated GIF.

## Face displays

### HUB75 RGB matrix panels

The default profile uses two chained 64×32 HUB75 P3 panels. Set the dimensions of each panel and the number of panels in the chain.

```cpp
#define PANEL_RES_X 64
#define PANEL_RES_Y 32
#define PANEL_CHAIN 2
```

HUB75 uses the panel driver's default GPIO mapping, with address line E on GPIO 18. Check the wiring and keep the panel's GPIOs free of conflicts with the fans and ears. [HUB75 face driver](../src/FaceDisplay/P3MatrixFaceDisplay.cpp)

### NeoPixel matrix panels

Define all four `FACE_NEOPIXEL_*` settings to select the NeoPixel driver. It takes precedence if all four settings and the HUB75 settings are present. The firmware maps a pair of 16×16 serpentine matrices and rotates the right panel's coordinates by 180°.

```cpp
#define FACE_NEOPIXEL_PANEL_WIDTH 16
#define FACE_NEOPIXEL_PANEL_HEIGHT 16
#define FACE_NEOPIXEL_OUT_L 32
#define FACE_NEOPIXEL_OUT_R 33
```

The example uses GPIOs 32 and 33 for the face. Update the fan and ear pins to match your wiring. The NeoPixel board profile pairs these face pins with a fan on GPIO 26 and an ear output on GPIO 27. [Example NeoPixel profile](../src/config.nio.hpp)

## Ear displays

Define up to four NeoPixel outputs using `Display_1` through `Display_4`. Each numbered display uses one output GPIO and can drive one panel or a daisy chain of identical panels. For example, connect the first panel's data output to the second panel's data input to run two 80-LED circles from GPIO 33.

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

`Display_N_Name` defaults to the slot name and `Display_N_CHAIN_LENGTH` defaults to 1. For older configurations, `Display_N_CHAIN_LENGHT` is accepted when `Display_N_CHAIN_LENGTH` is absent. Choose a free output GPIO for each chain. Firmware builds warn about invalid settings and skip the affected output.

All panels use the existing ear brightness. Gradients and GIF frames repeat on each panel in a chain. The legacy `EAR_FULL_CIRCLE_MATRIX`, `EAR_RING_LED_COUNT`, `EAR_RING_RADIUS`, and `DATA_PIN_EARS` settings apply when no numbered display is configured.

### Ear GIFs

Upload a GIF with File Manager, then select **GIF** under **Ear mode** in the emotion editor and choose the ear file. Each ear panel shows the same frame at the same time. The image is centered and scaled to fit the panel layout while preserving its aspect ratio. The face and ears can use different files and play at their own frame rates.

To configure an ear GIF over HTTP, send `POST /emotion` or `PUT /emotion` with this body.

```json
{
  "name": "Stage",
  "path": "/anims/stage-face.gif",
  "earColorMode": "gif",
  "earPicture": { "path": "/anims/stage-ears.gif" }
}
```

The device reads the ear GIF dimensions from the file and saves them as `earPicture.width` and `earPicture.height`. `GET /emotion` and `GET /emotions` return the saved picture metadata. If the GIF is unavailable during playback, the ear panels use the emotion’s `earColor`.
