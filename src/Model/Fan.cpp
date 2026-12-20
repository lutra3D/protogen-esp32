#include "Fan.hpp"

#include <algorithm>
#include <cmath>

#include "Drivers/FanDriver.hpp"

constexpr int Fan::kMaxDutyCycle;

bool Fan::begin() {
  return driver().begin() && driver().update(dutyCycle_);
}

bool Fan::setDutyCycle(int dutyCycle) {
  if (dutyCycle < minDutyCycle_ || dutyCycle > kMaxDutyCycle || !driver().update(dutyCycle)) {
    return false;
  }
  dutyCycle_ = dutyCycle;
  return true;
}

float Fan::getDutyCyclePercent() const {
  const int range = kMaxDutyCycle - minDutyCycle_;
  return range == 0 ? 100.0f : (dutyCycle_ - minDutyCycle_) * 100.0f / range;
}

bool Fan::setDutyCyclePercent(float percent) {
  if (!(percent >= 0.0f && percent <= 100.0f)) {
    return false;
  }
  const int range = kMaxDutyCycle - minDutyCycle_;
  return setDutyCycle(minDutyCycle_ + std::lround(percent * range / 100.0f));
}

bool Fan::adjustDutyCyclePercent(int percent) {
  if (percent < -100 || percent > 100) {
    return false;
  }
  const int range = kMaxDutyCycle - minDutyCycle_;
  int step = std::lround(percent * range / 100.0f);
  if (step == 0 && percent != 0 && range != 0) {
    // Even a small usable range should respond to speed-up and speed-down.
    step = percent > 0 ? 1 : -1;
  }
  const int duty = std::min(kMaxDutyCycle, std::max(int(minDutyCycle_), dutyCycle_ + step));
  return setDutyCycle(duty);
}

void Fan::serialize(JsonObject json, JsonFormat format) const {
  if (format == JsonFormat::Settings) {
    json["dutyCycle"] = dutyCycle_;
    return;
  }

  json["name"] = name_;
  json["duty"] = dutyCycle_;
  json["percent"] = getDutyCyclePercent();
  json["minDuty"] = minDutyCycle_;
}

bool Fan::deserialize(JsonObjectConst json) {
  const JsonVariantConst dutyCycle = json["dutyCycle"];
  return dutyCycle.is<int>() && setDutyCycle(dutyCycle.as<int>());
}
