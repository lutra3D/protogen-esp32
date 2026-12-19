#ifndef FAN_DRIVER_HPP
#define FAN_DRIVER_HPP

#include <stdint.h>

class FanDriver {
public:
  virtual ~FanDriver() = default;
  virtual bool begin() = 0;
  virtual bool update(uint8_t dutyCycle) = 0;
};

#endif // FAN_DRIVER_HPP
