#ifndef I2C_FAN_HPP
#define I2C_FAN_HPP

#include "Fan.hpp"
#include "Drivers/Emc2302FanDriver.hpp"

class I2CFan final : public Fan {
public:
  I2CFan(const char *name, uint8_t defaultDutyCycle, uint8_t minDutyCycle,
         Emc2302FanDriver::Config config)
      : Fan(name, defaultDutyCycle, minDutyCycle), driver_(config) {}

private:
  FanDriver &driver() override { return driver_; }

  Emc2302FanDriver driver_;
};

#endif // I2C_FAN_HPP
