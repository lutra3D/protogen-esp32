#ifndef FAN_CONFIG_HPP
#define FAN_CONFIG_HPP

#include <array>

#include "config.hpp"
#include "FanConfigDefaults.hpp"
#include "FanConfigEntry.hpp"
#include "Model/Fan.hpp"

#ifndef Fan1
#error "Configure at least Fan1 in config.hpp"
#endif

#ifdef Fan5
#error "Configure at most four fans (Fan1 through Fan4)"
#endif

class FanController;

class FanConfig {
public:
  static FanController createController();

  static constexpr bool usesEsp32Pin(int64_t pin) {
    return usesEsp32Pin(pin, fanCount());
  }

private:
  static constexpr auto I2C_OPEN_DRAIN = Emc2302DriveMode::OpenDrain;
  static constexpr auto I2C_PUSH_PULL = Emc2302DriveMode::PushPull;

  struct DefaultPwmFrequency {};

  static constexpr int64_t selectFrequency(DefaultPwmFrequency, int64_t fallback) {
    return fallback;
  }

  static constexpr int64_t selectFrequency(int64_t frequency, int64_t) {
    return frequency;
  }

  static constexpr size_t kMaxFans = 4;
  using Entries = std::array<FanConfigEntry, kMaxFans>;

#define CONFIG_ESP32_PWM(n) \
  {n, FanDriverType::Esp32, Fan##n##_Name, Fan##n##_Pin, \
   selectFrequency(Fan##n##_Frequency, Fan::kDefaultEsp32Frequency), I2C_OPEN_DRAIN, Fan##n##_MinDuty}
#define CONFIG_I2C_PWM(n) \
  {n, FanDriverType::Emc2302, Fan##n##_Name, Fan##n##_Address, \
   selectFrequency(Fan##n##_Frequency, Fan::kDefaultEmc2302Frequency), Fan##n##_DriveMode, Fan##n##_MinDuty}
#define SELECT_DRIVER(driver, n) CONFIG_##driver(n)
#define EXPAND_DRIVER(driver, n) SELECT_DRIVER(driver, n)
#define FAN_CONFIG(n) EXPAND_DRIVER(Fan##n, n)
  static constexpr const Entries entries() {
    return {{
      FAN_CONFIG(1),
#ifdef Fan2
      FAN_CONFIG(2),
#endif
#ifdef Fan3
      FAN_CONFIG(3),
#endif
#ifdef Fan4
      FAN_CONFIG(4),
#endif
    }};
  }
#undef FAN_CONFIG
#undef EXPAND_DRIVER
#undef SELECT_DRIVER
#undef CONFIG_I2C_PWM
#undef CONFIG_ESP32_PWM

  static constexpr FanConfigEntry fanAt(size_t index) { return entries()[index]; }

  static constexpr size_t fanCount(size_t length = kMaxFans) {
    return length == 0 || fanAt(length - 1).number != 0 ? length : fanCount(length - 1);
  }

  static constexpr bool usesEsp32Pin(int64_t pin, size_t preceding) {
    return preceding > 0 && ((fanAt(preceding - 1).driver == FanDriverType::Esp32 &&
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

#endif // FAN_CONFIG_HPP
