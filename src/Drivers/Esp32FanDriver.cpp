#include "Esp32FanDriver.hpp"

#include <Arduino.h>

bool Esp32FanDriver::begin() {
  constexpr uint8_t kPwmResolution = 8;
  ready_ = ledcSetup(config_.channel, config_.frequency, kPwmResolution) > 0;
  if (ready_) {
    pinMode(config_.pin, OUTPUT);
    ledcAttachPin(config_.pin, config_.channel);
  }
  return ready_;
}

bool Esp32FanDriver::update(uint8_t dutyCycle) {
  if (!ready_) {
    return false;
  }
  ledcWrite(config_.channel, dutyCycle);
  return true;
}
