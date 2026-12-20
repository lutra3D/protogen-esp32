#ifndef FAN_CONFIG_ENTRY_HPP
#define FAN_CONFIG_ENTRY_HPP

#include <stdint.h>

#include "Drivers/Emc2302DriveMode.hpp"
#include "FanDriverType.hpp"

struct FanConfigEntry {
  int number;
  FanDriverType driver;
  const char *name;
  int target;
  int64_t frequency;
  Emc2302DriveMode driveMode;
  int minDuty;
};

#endif // FAN_CONFIG_ENTRY_HPP
