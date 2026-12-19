#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <Arduino.h>

//Config for Lutra3D main board v1 with Lutra3D headphone display v1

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
constexpr int FAN_DEFAULT_DUTY_CYCLE = 100;
constexpr uint32_t FAN_PWM_FREQUENCY = 25000; // Default ESP32 PWM frequency in Hz.
#define FAN_LIST(X) X(1)
#define Fan1 ESP32_PWM
#define Fan1_Name "Front"
// #define Fan1_Frequency 25000 // Optional PWM frequency in Hz.
// #define Fan1_MinDuty 140 // Optional minimum raw duty from 0 to 255.
// #define Fan1_DriveMode I2C_PUSH_PULL // EMC2302 only. Defaults to I2C_OPEN_DRAIN.
#define Fan1_Pin 35 // Input-only on classic ESP32. Select an output GPIO before use.

// Ear LED configuration
// Lutra3D headphone display v1 - 80 LED full circle matrix
#define Display_1 NEOPIXEL
#define Display_1_Name "Ear L"
#define Display_1_Type FULL_CIRCLE_80
#define Display_1_CHAIN_LENGTH 1
#define Display_1_PIN 33

#define Display_2 NEOPIXEL
#define Display_2_Name "Ear R"
#define Display_2_Type FULL_CIRCLE_80
#define Display_2_CHAIN_LENGTH 1
#define Display_2_PIN 32

constexpr uint8_t PIN_SDA = 21;
constexpr uint8_t PIN_SCL = 22;

constexpr bool ALLOW_ALL_FILE_CHANGES = true;

#endif // CONFIG_HPP
