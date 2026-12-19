#include "FanController.hpp"

#include <Arduino.h>

void FanController::begin() {
  // The shared Wire bus is started by tiltController before fan initialization.
  Serial.printf("[I] Initializing %u configured fan(s)\n", unsigned(count_));
  for (size_t i = 0; i < count_; ++i) {
    Fan &fan = *fans_[i];
    Serial.printf("[I] Fan %u (%s): starting PWM, initial duty %d/%d\n",
                  unsigned(i), fan.name(), fan.getDutyCycle(), getMaxDutyCycle());
    if (fan.begin()) {
      Serial.printf("[I] Fan %u (%s): initial PWM duty applied\n", unsigned(i), fan.name());
    } else {
      Serial.printf("[E] Fan %u (%s): initialization failed\n", unsigned(i), fan.name());
    }
  }
}

bool FanController::setDutyCycle(int duty, size_t index) {
  Fan *fan = getFan(index);
  return fan && fan->setDutyCycle(duty);
}

bool FanController::setDutyCyclePercent(float percent, size_t index) {
  if (!(percent >= 0 && percent <= 100)) return false;
  return setDutyCycle(static_cast<int>((percent / 100.f) * getMaxDutyCycle()), index);
}

int FanController::getDutyCycle(size_t index) const {
  const Fan *fan = getFan(index);
  return fan ? fan->getDutyCycle() : -1;
}

float FanController::getDutyCyclePercent(size_t index) const {
  return static_cast<float>(getDutyCycle(index)) / getMaxDutyCycle() * 100.f;
}
