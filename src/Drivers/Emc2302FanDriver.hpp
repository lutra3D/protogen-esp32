#ifndef EMC2302_FAN_DRIVER_HPP
#define EMC2302_FAN_DRIVER_HPP

#include "FanDriver.hpp"

class Emc2302FanDriver final : public FanDriver {
public:
  struct Config {
    uint8_t address;
    uint8_t channel;
  };

  explicit Emc2302FanDriver(Config config) : config_(config) {}
  bool begin() override;
  bool update(uint8_t dutyCycle) override;

private:
  const Config config_;
  bool ready_ = false;
};

#endif // EMC2302_FAN_DRIVER_HPP
