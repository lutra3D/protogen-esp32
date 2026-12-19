#pragma once

#include "config.hpp"
#include "Drivers/Emc2302FanDriver.hpp"

namespace FanConfig {
enum class Driver { Esp32, Emc2302 };
struct Config {
  int number;
  Driver driver;
  const char *name;
  int target;
  int64_t frequency;
};

constexpr int64_t esp32Frequency(int64_t frequency = FAN_PWM_FREQUENCY) {
  return frequency;
}

constexpr int64_t emc2302Frequency(int64_t frequency = Emc2302FanDriver::kDefaultFrequency) {
  return frequency;
}

#define CONFIG_ESP32_PWM(n, ...) {n, Driver::Esp32, Fan##n##_Name, Fan##n##_Pin, esp32Frequency(__VA_ARGS__)},
#define CONFIG_I2C_PWM(n, ...) {n, Driver::Emc2302, Fan##n##_Name, Fan##n##_Address, emc2302Frequency(__VA_ARGS__)},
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
