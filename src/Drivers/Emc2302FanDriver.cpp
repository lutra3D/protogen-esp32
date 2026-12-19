#include "Emc2302FanDriver.hpp"

#include <Arduino.h>
#include <Wire.h>

namespace {

// EMC2301/2/3/5 datasheet DS20006532A, sections 5.9, 5.11 and 6.
constexpr uint8_t kProductIdRegister = 0xFD;
constexpr uint8_t kEmc2302ProductId = 0x36;
constexpr uint8_t kManufacturerIdRegister = 0xFE;
constexpr uint8_t kMicrochipManufacturerId = 0x5D;
constexpr uint8_t kPwmPolarityRegister = 0x2A;
constexpr uint8_t kPwmOutputConfigurationRegister = 0x2B;
constexpr uint8_t kPwmBaseRegister = 0x2D;
constexpr uint8_t kPwmDividerRegister = 0x31;
constexpr uint8_t kFanDriveRegister = 0x30;
constexpr uint8_t kFanConfigurationRegister = 0x32;
constexpr uint8_t kFanTachHighRegister = 0x3E;
constexpr uint8_t kFanRegisterStride = 0x10;
constexpr uint8_t kEnableClosedLoop = 0x80;
constexpr uint16_t kTachometerFullScale = 0x1FFF;

bool readRegisters(uint8_t address, uint8_t reg, uint8_t *values, size_t count) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(address, count, true) != count) {
    return false;
  }
  for (size_t i = 0; i < count; ++i) {
    values[i] = Wire.read();
  }
  return true;
}

bool readRegister(uint8_t address, uint8_t reg, uint8_t &value) {
  return readRegisters(address, reg, &value, 1);
}

bool writeRegister(uint8_t address, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool writeRegisterField(uint8_t address, uint8_t reg, uint8_t mask, uint8_t field) {
  uint8_t current;
  if (!readRegister(address, reg, current)) {
    return false;
  }
  const uint8_t updated = (current & ~mask) | (field & mask);
  return updated == current || writeRegister(address, reg, updated);
}

void logStartupTachometer(uint8_t address, uint8_t channel) {
  // Sample the tachometer without clearing the chip's latched fault flags.
  uint8_t tach[2];
  if (!readRegisters(address, kFanTachHighRegister + channel * kFanRegisterStride,
                     tach, sizeof(tach))) {
    Serial.println(F("[W] EMC2302 tachometer read failed"));
    return;
  }
  const uint16_t count = (uint16_t(tach[0]) << 5) | (tach[1] >> 3);
  if (count == 0 || count == kTachometerFullScale) {
    Serial.println(F("[I] EMC2302: no valid tachometer sample at startup"));
    return;
  }
  Serial.printf("[I] EMC2302: startup tachometer count %u\n", unsigned(count));
}

} // namespace

bool Emc2302FanDriver::begin() {
  ready_ = false;
  Serial.printf("[I] EMC2302 PWM: I2C address 0x%02X, output %u, %u Hz\n",
                unsigned(config_.address), unsigned(config_.channel) + 1,
                unsigned(config_.frequency.hz));
  uint8_t productId, manufacturerId;
  if (!readRegister(config_.address, kProductIdRegister, productId) ||
      !readRegister(config_.address, kManufacturerIdRegister, manufacturerId)) {
    Serial.printf("[E] EMC2302 at 0x%02X did not respond\n", config_.address);
    return false;
  }
  if (productId != kEmc2302ProductId || manufacturerId != kMicrochipManufacturerId) {
    Serial.printf("[E] Unexpected device at 0x%02X (product 0x%02X, manufacturer 0x%02X)\n",
                  config_.address, productId, manufacturerId);
    return false;
  }
  Serial.printf("[I] EMC2302 at 0x%02X connected (product 0x%02X, manufacturer 0x%02X)\n",
                unsigned(config_.address), unsigned(productId), unsigned(manufacturerId));

  // The chip can retain its mode across an ESP32 reboot. Fan Drive Setting
  // writes have no effect while the closed-loop RPM algorithm is enabled.
  const uint8_t reg = kFanConfigurationRegister + config_.channel * kFanRegisterStride;
  uint8_t config;
  if (!readRegister(config_.address, reg, config) ||
      ((config & kEnableClosedLoop) &&
       !writeRegister(config_.address, reg, config & ~kEnableClosedLoop))) {
    Serial.println(F("[E] EMC2302 could not select direct PWM mode"));
    return false;
  }

  const uint8_t shift = 2 * config_.channel;
  const uint8_t dividerRegister = kPwmDividerRegister + config_.channel * kFanRegisterStride;
  if (!writeRegisterField(config_.address, kPwmBaseRegister,
                          0x03 << shift, config_.frequency.base << shift) ||
      !writeRegister(config_.address, dividerRegister, config_.frequency.divider)) {
    Serial.printf("[E] EMC2302 could not set %u Hz PWM\n", unsigned(config_.frequency.hz));
    return false;
  }

  const uint8_t channelBit = 1U << config_.channel;
  const bool pushPull = config_.driveMode == DriveMode::PushPull;
  // The polarity and output mode registers are shared by both channels.
  if (!writeRegisterField(config_.address, kPwmPolarityRegister, channelBit, 0) ||
      !writeRegisterField(config_.address, kPwmOutputConfigurationRegister,
                          channelBit, pushPull ? channelBit : 0)) {
    Serial.println(F("[E] EMC2302 could not configure PWM output mode"));
    return false;
  }

  Serial.printf("[I] EMC2302 output configured for active-high, %s direct PWM\n",
                pushPull ? "push-pull" : "open-drain");
  logStartupTachometer(config_.address, config_.channel);
  ready_ = true;
  return true;
}

bool Emc2302FanDriver::update(uint8_t dutyCycle) {
  const uint8_t reg = kFanDriveRegister + config_.channel * kFanRegisterStride;
  return ready_ && writeRegister(config_.address, reg, dutyCycle);
}
