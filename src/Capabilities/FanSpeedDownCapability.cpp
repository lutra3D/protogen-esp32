#include "Capabilities/FanSpeedDownCapability.hpp"

FanSpeedDownCapability::FanSpeedDownCapability(
    FanController &fanController,
    std::function<void()> onSettingsChanged)
    : Capability(F("fan_speed_down")),
      fanController_(fanController),
      onSettingsChanged_(onSettingsChanged)
{
}

bool FanSpeedDownCapability::handle()
{
  Fan *fan = fanController_.getFan(0);
  if (!fan || !fan->adjustDutyCyclePercent(-20))
  {
    return false;
  }

  if (onSettingsChanged_)
  {
    onSettingsChanged_();
  }

  return true;
}
