#ifndef EMC2302_FAN_DRIVER_HPP
#define EMC2302_FAN_DRIVER_HPP

#include <stddef.h>

#include "FanDriver.hpp"

class Emc2302FanDriver final : public FanDriver {
public:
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
  // EMC2301/2/3/5 datasheet DS20006532A, sections 5.9, 5.11 and 6.
  static constexpr uint8_t kProductIdRegister = 0xFD;
  static constexpr uint8_t kEmc2302ProductId = 0x36;
  static constexpr uint8_t kManufacturerIdRegister = 0xFE;
  static constexpr uint8_t kMicrochipManufacturerId = 0x5D;
  static constexpr uint8_t kPwmPolarityRegister = 0x2A;
  static constexpr uint8_t kPwmOutputConfigurationRegister = 0x2B;
  static constexpr uint8_t kPwmBaseRegister = 0x2D;
  static constexpr uint8_t kPwmDividerRegister = 0x31;
  static constexpr uint8_t kFanDriveRegister = 0x30;
  static constexpr uint8_t kFanConfigurationRegister = 0x32;
  static constexpr uint8_t kFanTachHighRegister = 0x3E;
  static constexpr uint8_t kFanRegisterStride = 0x10;
  static constexpr uint8_t kEnableClosedLoop = 0x80;
  static constexpr uint16_t kTachometerFullScale = 0x1FFF;

  bool readRegisters(uint8_t reg, uint8_t *values, size_t count) const;
  bool readRegister(uint8_t reg, uint8_t &value) const;
  bool writeRegister(uint8_t reg, uint8_t value) const;
  bool writeRegisterField(uint8_t reg, uint8_t mask, uint8_t field) const;
  void logStartupTachometer() const;

  // Nominal base frequencies in register encoding order (datasheet Table 4-2).
  static constexpr uint16_t baseHz(uint8_t base) {
    return base == 0 ? 26000 : base == 1 ? 19531 : base == 2 ? 4882 : 2441;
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
