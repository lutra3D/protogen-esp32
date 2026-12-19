#ifndef FAN_HPP
#define FAN_HPP

#include <ArduinoJson.h>

class FanDriver;

class Fan {
public:
  static constexpr int kMaxDutyCycle = 255;

  virtual ~Fan() = default;

  const char *name() const { return name_; }
  int getDutyCycle() const { return dutyCycle_; }
  bool setDutyCycle(int dutyCycle);
  bool begin();

  void serialize(JsonObject json) const;
  bool deserialize(JsonObjectConst json);

protected:
  Fan(const char *name, uint8_t defaultDutyCycle)
      : name_(name), dutyCycle_(defaultDutyCycle) {}

  virtual FanDriver &driver() = 0;

private:
  const char *const name_;
  uint8_t dutyCycle_;
};

#endif // FAN_HPP
