#include "Esp32FanDriver.hpp"

#include <Arduino.h>

bool Esp32FanDriver::begin() {
  constexpr uint8_t kPwmResolution = 8;
  Serial.printf("[I] ESP32 PWM: GPIO %u, LEDC channel %u, requested %lu Hz\n",
                unsigned(config_.pin), unsigned(config_.channel),
                static_cast<unsigned long>(config_.frequency));
  const uint32_t actualFrequency = ledcSetup(config_.channel, config_.frequency, kPwmResolution);
  ready_ = actualFrequency > 0;
  if (ready_) {
    pinMode(config_.pin, OUTPUT);
    ledcAttachPin(config_.pin, config_.channel);
    if (actualFrequency != config_.frequency) {
      Serial.printf("[I] ESP32 PWM: actual frequency %lu Hz\n",
                    static_cast<unsigned long>(actualFrequency));
    }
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
