#pragma once

#include <array>

#include "config.hpp"
#include "FanConfigDefaults.hpp"
#include "Drivers/Emc2302FanDriver.hpp"
#include "Model/Fan.hpp"

class FanController;

class FanConfig {
public:
  static FanController createController();

  static constexpr bool usesEsp32Pin(int64_t pin) {
    return usesEsp32Pin(pin, kFanCount);
  }

private:
  enum class Driver { Esp32, Emc2302 };
  static constexpr auto I2C_OPEN_DRAIN = Emc2302FanDriver::DriveMode::OpenDrain;
  static constexpr auto I2C_PUSH_PULL = Emc2302FanDriver::DriveMode::PushPull;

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
  static constexpr int64_t selectFrequency(DefaultPwmFrequency, int64_t fallback) {
    return fallback;
  }

  static constexpr int64_t selectFrequency(int64_t frequency, int64_t) {
    return frequency;
  }

  template<uint32_t DefaultFrequency>
  static constexpr int64_t configuredFrequency(int64_t frequency = DefaultFrequency) {
    return frequency;
  }

#define COUNT_FAN(...) + 1
  static constexpr size_t kFanCount = 0 FAN_LIST(COUNT_FAN);
#undef COUNT_FAN
  static_assert(kFanCount > 0, "FAN_LIST must contain at least one fan");

  using Entries = std::array<Config, kFanCount>;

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
  static constexpr const Entries entries() {
    return {{ FAN_LIST(FAN_CONFIG) }};
  }
#undef FAN_CONFIG
#undef EXPAND_DRIVER
#undef SELECT_DRIVER
#undef CONFIG_I2C_PWM
#undef CONFIG_ESP32_PWM

  static constexpr Config fanAt(size_t index) { return entries()[index]; }

  static constexpr bool usesEsp32Pin(int64_t pin, size_t preceding) {
    return preceding > 0 && ((fanAt(preceding - 1).driver == Driver::Esp32 &&
        fanAt(preceding - 1).target == pin) || usesEsp32Pin(pin, preceding - 1));
  }

  static constexpr int i2cChannel(int address, size_t preceding);
  static constexpr int esp32FanCount(int64_t frequency, size_t length);
  static constexpr int esp32GroupSize(size_t index);
  static constexpr int esp32GroupStart(int64_t frequency, size_t index = 0);
  static constexpr bool validPin(int pin);
  static constexpr bool consecutive(size_t length);

  template<size_t Number>
  static Fan *makeFan();
};
