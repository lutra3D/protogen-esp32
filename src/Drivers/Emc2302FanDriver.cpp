#include "Emc2302FanDriver.hpp"

#include <Arduino.h>
#include <Wire.h>

namespace {

// EMC2301/2/3/5 datasheet DS20006532A, sections 5.9, 5.11 and 6.
constexpr uint8_t kProductIdRegister = 0xFD;
constexpr uint8_t kEmc2302ProductId = 0x36;
constexpr uint8_t kManufacturerIdRegister = 0xFE;
constexpr uint8_t kMicrochipManufacturerId = 0x5D;
constexpr uint8_t kPwmBaseRegister = 0x2D;
constexpr uint8_t kPwmDividerRegister = 0x31;
constexpr uint8_t kFanDriveRegister = 0x30;
constexpr uint8_t kFanConfigurationRegister = 0x32;
constexpr uint8_t kFanRegisterStride = 0x10;
constexpr uint8_t kEnableClosedLoop = 0x80;

bool readRegister(uint8_t address, uint8_t reg, uint8_t &value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(address, size_t{1}, true) != 1) {
    return false;
  }
  value = Wire.read();
  return true;
}

bool writeRegister(uint8_t address, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

} // namespace

bool Emc2302FanDriver::begin() {
  ready_ = false;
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

  // The chip can retain its mode across an ESP32 reboot. Fan Drive Setting
  // writes have no effect while the closed-loop RPM algorithm is enabled.
  const uint8_t reg = kFanConfigurationRegister + config_.channel * kFanRegisterStride;
  uint8_t config;
  if (!readRegister(config_.address, reg, config) ||
      ((config & kEnableClosedLoop) &&
       !writeRegister(config_.address, reg, config & ~kEnableClosedLoop))) {
    return false;
  }

  const uint8_t shift = 2 * config_.channel;
  const uint8_t dividerRegister = kPwmDividerRegister + config_.channel * kFanRegisterStride;
  uint8_t baseConfig;
  if (!readRegister(config_.address, kPwmBaseRegister, baseConfig)) {
    return false;
  }
  // Base 00b with a divider of one gives 26 kHz. Preserve the other
  // output's base field and restore this output even after a warm reboot.
  baseConfig &= ~(0x03 << shift);
  if (!writeRegister(config_.address, kPwmBaseRegister, baseConfig) ||
      !writeRegister(config_.address, dividerRegister, 1)) {
    return false;
  }

  ready_ = true;
  return true;
}

bool Emc2302FanDriver::update(uint8_t dutyCycle) {
  const uint8_t reg = kFanDriveRegister + config_.channel * kFanRegisterStride;
  return ready_ && writeRegister(config_.address, reg, dutyCycle);
}
