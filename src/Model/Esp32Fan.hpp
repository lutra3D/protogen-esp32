#ifndef ESP32_FAN_HPP
#define ESP32_FAN_HPP

#include "Fan.hpp"
#include "Drivers/Esp32FanDriver.hpp"

class Esp32Fan final : public Fan {
public:
  Esp32Fan(const char *name, uint8_t defaultDutyCycle, uint8_t minDutyCycle,
           Esp32FanDriver::Config config)
      : Fan(name, defaultDutyCycle, minDutyCycle), driver_(config) {}

private:
  FanDriver &driver() override { return driver_; }

  Esp32FanDriver driver_;
};

#endif // ESP32_FAN_HPP
