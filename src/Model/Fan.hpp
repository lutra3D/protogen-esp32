#ifndef FAN_HPP
#define FAN_HPP

#include <ArduinoJson.h>

class FanDriver;

class Fan {
public:
  static constexpr int kMaxDutyCycle = 255;

  virtual ~Fan() = default;

  const char *name() const { return name_; }
  int getMinDutyCycle() const { return minDutyCycle_; }
  int getDutyCycle() const { return dutyCycle_; }
  bool setDutyCycle(int dutyCycle);
  float getDutyCyclePercent() const;
  bool setDutyCyclePercent(float percent);
  bool adjustDutyCyclePercent(int percent);
  bool begin();

  void serialize(JsonObject json) const;
  bool deserialize(JsonObjectConst json);

protected:
  Fan(const char *name, uint8_t defaultDutyCycle, uint8_t minDutyCycle)
      : name_(name), minDutyCycle_(minDutyCycle),
        dutyCycle_(defaultDutyCycle < minDutyCycle ? minDutyCycle : defaultDutyCycle) {}

  virtual FanDriver &driver() = 0;

private:
  const char *const name_;
  const uint8_t minDutyCycle_;
  uint8_t dutyCycle_;
};

#endif // FAN_HPP
