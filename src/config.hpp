#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <Arduino.h>

// Bluetooth LE configuration
constexpr char BLE_NAME[] = "Proto";

// Wi-Fi configuration
constexpr char WIFI_NAME[] = "Proto";
constexpr char WIFI_PASS[] = "Test123456!";

// HUB75 P3 Display configuration
#define PANEL_RES_X 64
#define PANEL_RES_Y 32
#define PANEL_CHAIN 2

// Neopixel matrix configuration
// Uncomment to use two Neopixel face panels instead of HUB75.
//#define FACE_NEOPIXEL_PANEL_WIDTH 16 // Width of each Neopixel matrix panel
//#define FACE_NEOPIXEL_PANEL_HEIGHT 16 // Height of each Neopixel matrix panel
//#define FACE_NEOPIXEL_OUT_L 32 // GPIO pin for left Neopixel matrix
//#define FACE_NEOPIXEL_OUT_R 33 // GPIO pin for right Neopixel matrix

// Fan configuration
constexpr uint8_t FAN_PWM_PIN = 32;
constexpr uint8_t FAN_PWM_CHANNEL = 0;
constexpr uint32_t FAN_PWM_FREQUENCY = 25000;
constexpr uint8_t FAN_PWM_RESOLUTION = 8;

// Ear LED configuration
// Define Display_1 through Display_4 here for separate NeoPixel outputs (see README).
// The following settings apply when no numbered display is configured.
// Set to 1 for the 80-LED 10x10 circle with serpentine rows.
#ifndef EAR_FULL_CIRCLE_MATRIX
#define EAR_FULL_CIRCLE_MATRIX 0
#endif

// Hollow circle geometry.
constexpr uint16_t EAR_RING_LED_COUNT = 32;
constexpr float EAR_RING_RADIUS = 61.0f;

constexpr uint8_t DATA_PIN_EARS = 33;

constexpr uint8_t PIN_SDA = 21;
constexpr uint8_t PIN_SCL = 22;

constexpr bool ALLOW_ALL_FILE_CHANGES = true;

#endif // CONFIG_HPP
