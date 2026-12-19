#include "Capabilities/FanSpeedUpCapability.hpp"

FanSpeedUpCapability::FanSpeedUpCapability(
    FanController &fanController,
    std::function<void()> onSettingsChanged)
    : Capability(F("fan_speed_up")),
      fanController_(fanController),
      onSettingsChanged_(onSettingsChanged)
{
}

bool FanSpeedUpCapability::handle()
{
  Fan *fan = fanController_.getFan(0);
  if (!fan || !fan->adjustDutyCyclePercent(20))
  {
    return false;
  }

  if (onSettingsChanged_)
  {
    onSettingsChanged_();
  }

  return true;
}
