#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <Arduino.h>

//Config for Lutra3D main board v1 with Lutra3D headphone display v1

// Bluetooth LE configuration
constexpr char BLE_NAME[] = "Proto";

// Wi-Fi configuration
constexpr char WIFI_NAME[] = "Proto";
constexpr char WIFI_PASS[] = "Test123456!";

// HUB75 P3 MAtrix face Display configuration
#define PANEL_RES_X 64
#define PANEL_RES_Y 32
#define PANEL_CHAIN 2

// Fan configuration
#define Fan1 I2C_PWM
#define Fan1_Name "Front"
#define Fan1_Address 0x2F
#define Fan1_Frequency 125
#define Fan1_DriveMode I2C_PUSH_PULL

#define Fan2 I2C_PWM
#define Fan2_Name "Side"
#define Fan2_Address 0x2F
#define Fan2_Frequency 125
#define Fan2_DriveMode I2C_PUSH_PULL

// Ear LED configuration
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
