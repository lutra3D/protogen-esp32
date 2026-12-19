#ifndef ESP32_FAN_DRIVER_HPP
#define ESP32_FAN_DRIVER_HPP

#include "FanDriver.hpp"

class Esp32FanDriver final : public FanDriver {
public:
  struct Config {
    uint8_t pin;
    uint8_t channel;
    uint32_t frequency;
  };

  explicit Esp32FanDriver(Config config) : config_(config) {}
  bool begin() override;
  bool update(uint8_t dutyCycle) override;

private:
  const Config config_;
  bool ready_ = false;
};

#endif // ESP32_FAN_DRIVER_HPP
