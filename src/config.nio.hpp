#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <Arduino.h>

//Config for lutra3d nio board with ESP32-WROOM-32

// Bluetooth LE configuration
constexpr char BLE_NAME[] = "Nio Proto";

// Wi-Fi configuration
constexpr char WIFI_NAME[] = "Nio Proto";
constexpr char WIFI_PASS[] = "Test123456!";

// Neopixel face matrix configuration
#define FACE_NEOPIXEL_PANEL_WIDTH 16 // Width of each Neopixel matrix panel
#define FACE_NEOPIXEL_PANEL_HEIGHT 16 // Height of each Neopixel matrix panel
#define FACE_NEOPIXEL_OUT_L 32 // GPIO pin for left Neopixel matrix
#define FACE_NEOPIXEL_OUT_R 33 // GPIO pin for right Neopixel matrix

// Fan configuration
#define Fan1 ESP32_PWM
#define Fan1_Name "Fan L"
#define Fan1_Pin 25

#define Fan2 ESP32_PWM
#define Fan2_Name "Fan R"
#define Fan2_Pin 26

// Ear LED configuration
// Two identical hollow circles share this NeoPixel output.
#define Display_1 NEOPIXEL
#define Display_1_Name "Ears"
#define Display_1_Type HOLLOW_CIRCLE
#define Display_1_Leds 12
#define Display_1_Radius 50.0f
#define Display_1_CHAIN_LENGTH 2
#define Display_1_PIN 27

constexpr uint8_t PIN_SDA = 21;
constexpr uint8_t PIN_SCL = 22;

constexpr bool ALLOW_ALL_FILE_CHANGES = true;

#endif // CONFIG_HPP
