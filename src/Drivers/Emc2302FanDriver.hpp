#ifndef EMC2302_FAN_DRIVER_HPP
#define EMC2302_FAN_DRIVER_HPP

#include "FanDriver.hpp"

class Emc2302FanDriver final : public FanDriver {
public:
  static constexpr uint16_t kDefaultFrequency = 26000;
  enum class DriveMode { OpenDrain, PushPull };

  struct PwmFrequency {
    uint16_t hz;
    uint8_t base;
    uint8_t divider;
  };

  struct Config {
    uint8_t address;
    uint8_t channel;
    PwmFrequency frequency;
    DriveMode driveMode;
  };

  static constexpr PwmFrequency pwmFrequency(int64_t hz) {
    return selectBase(hz, 0);
  }

  explicit Emc2302FanDriver(Config config) : config_(config) {}
  bool begin() override;
  bool update(uint8_t dutyCycle) override;

private:
  // Nominal base frequencies in register encoding order (datasheet Table 4-2).
  static constexpr uint16_t baseHz(uint8_t base) {
    return base == 0 ? kDefaultFrequency : base == 1 ? 19531 : base == 2 ? 4882 : 2441;
  }

  static constexpr PwmFrequency selectBase(int64_t hz, uint8_t base) {
    return hz <= 0 || base == 4 ? PwmFrequency{0, 0, 0} :
        baseHz(base) % hz == 0 && baseHz(base) / hz <= UINT8_MAX
            ? PwmFrequency{static_cast<uint16_t>(hz), base,
                           static_cast<uint8_t>(baseHz(base) / hz)}
            : selectBase(hz, base + 1);
  }

  const Config config_;
  bool ready_ = false;
};

#endif // EMC2302_FAN_DRIVER_HPP
