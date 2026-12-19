#include "Fan.hpp"

#include "Drivers/FanDriver.hpp"

bool Fan::begin() {
  return driver().begin() && driver().update(dutyCycle_);
}

bool Fan::setDutyCycle(int dutyCycle) {
  if (dutyCycle < 0 || dutyCycle > kMaxDutyCycle || !driver().update(dutyCycle)) {
    return false;
  }
  dutyCycle_ = dutyCycle;
  return true;
}

void Fan::serialize(JsonObject json) const {
  json["dutyCycle"] = dutyCycle_;
}

bool Fan::deserialize(JsonObjectConst json) {
  const JsonVariantConst dutyCycle = json["dutyCycle"];
  return dutyCycle.is<int>() && setDutyCycle(dutyCycle.as<int>());
}
