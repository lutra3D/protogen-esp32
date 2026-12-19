#pragma once

#include "config.hpp"
#include "FanConfigDefaults.hpp"
#include "Drivers/Emc2302FanDriver.hpp"
#include "Model/Fan.hpp"

namespace FanConfig {
enum class Driver { Esp32, Emc2302 };
constexpr auto I2C_OPEN_DRAIN = Emc2302FanDriver::DriveMode::OpenDrain;
constexpr auto I2C_PUSH_PULL = Emc2302FanDriver::DriveMode::PushPull;

struct Config {
  int number;
  Driver driver;
  const char *name;
  int target;
  int64_t frequency;
  Emc2302FanDriver::DriveMode driveMode;
  int minDuty;
};

struct DefaultPwmFrequency {};

// Keep accepting the optional frequency in FAN_LIST for existing configurations.
constexpr int64_t selectFrequency(DefaultPwmFrequency, int64_t fallback) {
  return fallback;
}

constexpr int64_t selectFrequency(int64_t frequency, int64_t) {
  return frequency;
}

template<uint32_t DefaultFrequency>
constexpr int64_t configuredFrequency(int64_t frequency = DefaultFrequency) {
  return frequency;
}

#define CONFIG_ESP32_PWM(n, ...) \
  {n, Driver::Esp32, Fan##n##_Name, Fan##n##_Pin, \
   selectFrequency(Fan##n##_Frequency, configuredFrequency<Fan::kDefaultEsp32Frequency>(__VA_ARGS__)), \
   I2C_OPEN_DRAIN, Fan##n##_MinDuty},
#define CONFIG_I2C_PWM(n, ...) \
  {n, Driver::Emc2302, Fan##n##_Name, Fan##n##_Address, \
   selectFrequency(Fan##n##_Frequency, configuredFrequency<Fan::kDefaultEmc2302Frequency>(__VA_ARGS__)), \
   Fan##n##_DriveMode, Fan##n##_MinDuty},
#define SELECT_DRIVER(driver, n, ...) CONFIG_##driver(n, __VA_ARGS__)
#define EXPAND_DRIVER(driver, n, ...) SELECT_DRIVER(driver, n, __VA_ARGS__)
#define FAN_CONFIG(n, ...) EXPAND_DRIVER(Fan##n, n, __VA_ARGS__)
constexpr Config fans[] = { FAN_LIST(FAN_CONFIG) };
constexpr size_t count = sizeof(fans) / sizeof(Config);
static_assert(count > 0, "FAN_LIST must contain at least one fan");

constexpr bool freePin(int64_t pin, size_t preceding) {
  return preceding == 0 || ((fans[preceding - 1].driver != Driver::Esp32 ||
      fans[preceding - 1].target != pin) && freePin(pin, preceding - 1));
}

} // namespace FanConfig
