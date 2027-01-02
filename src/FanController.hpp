#ifndef FAN_CONTROLLER_HPP
#define FAN_CONTROLLER_HPP

#include "StreamingListener.hpp"
#include "Model/Fan.hpp"

class FanController : public StreamingListener {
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

#endif // FAN_CONTROLLER_HPP
