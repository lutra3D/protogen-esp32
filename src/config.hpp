#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <Arduino.h>

//Config for ESP32-Trinity board with HUB75 header, gyroscope pins reused for LEDs and fans

// Bluetooth LE configuration
constexpr char BLE_NAME[] = "Proto";

// Wi-Fi configuration
constexpr char WIFI_NAME[] = "Proto";
constexpr char WIFI_PASS[] = "Test123456!";

// HUB75 P3 Face display
#define PANEL_RES_X 64
#define PANEL_RES_Y 32
#define PANEL_CHAIN 2

// Fan configuration Noctua 4020
#define Fan1 ESP32_PWM
#define Fan1_Name "Front fan"
#define Fan1_Pin 32

// Ear LED configuration
// Two identical hollow circles share this NeoPixel output.
#define Display_1 NEOPIXEL
#define Display_1_Name "Ears"
#define Display_1_Type HOLLOW_CIRCLE
#define Display_1_Leds 16
#define Display_1_Radius 61.0f
#define Display_1_CHAIN_LENGTH 2
#define Display_1_PIN 33

constexpr uint8_t PIN_SDA = 21;
constexpr uint8_t PIN_SCL = 22;

constexpr bool ALLOW_ALL_FILE_CHANGES = true;

#endif // CONFIG_HPP
