#ifndef FAN_CONTROLLER_HPP
#define FAN_CONTROLLER_HPP

#include "Model/Fan.hpp"

class FanController {
public:
  FanController(Fan *const *fans, size_t count) : fans_(fans), count_(count) {}
  void begin();
  Fan *getFan(size_t index) { return index < count_ ? fans_[index] : nullptr; }
  const Fan *getFan(size_t index) const { return index < count_ ? fans_[index] : nullptr; }
  size_t count() const { return count_; }
  bool setDutyCycle(int dutyCycle, size_t index = 0);
  bool setDutyCyclePercent(float percent, size_t index = 0);
  int getDutyCycle(size_t index = 0) const;
  int getMaxDutyCycle() const { return Fan::kMaxDutyCycle; }
  float getDutyCyclePercent(size_t index = 0) const;

private:
  Fan *const *fans_;
  size_t count_;
};

FanController initFans();

#endif // FAN_CONTROLLER_HPP
