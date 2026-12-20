#include "Emc2302FanDriver.hpp"

#include <Arduino.h>
#include <Wire.h>

bool Emc2302FanDriver::readRegisters(uint8_t reg, uint8_t *values, size_t count) const {
  Wire.beginTransmission(config_.address);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(config_.address, count, true) != count) {
    return false;
  }
  for (size_t i = 0; i < count; ++i) {
    values[i] = Wire.read();
  }
  return true;
}

bool Emc2302FanDriver::readRegister(uint8_t reg, uint8_t &value) const {
  return readRegisters(reg, &value, 1);
}

bool Emc2302FanDriver::writeRegister(uint8_t reg, uint8_t value) const {
  Wire.beginTransmission(config_.address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool Emc2302FanDriver::writeRegisterField(uint8_t reg, uint8_t mask, uint8_t field) const {
  uint8_t current;
  if (!readRegister(reg, current)) {
    return false;
  }
  const uint8_t updated = (current & ~mask) | (field & mask);
  return updated == current || writeRegister(reg, updated);
}

void Emc2302FanDriver::logStartupTachometer() const {
  // Sample the tachometer without clearing the chip's latched fault flags.
  uint8_t tach[2];
  if (!readRegisters(kFanTachHighRegister + config_.channel * kFanRegisterStride,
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

bool Emc2302FanDriver::begin() {
  ready_ = false;
  Serial.printf("[I] EMC2302 PWM: I2C address 0x%02X, output %u, %u Hz\n",
                unsigned(config_.address), unsigned(config_.channel) + 1,
                unsigned(config_.frequency.hz));
  uint8_t productId, manufacturerId;
  if (!readRegister(kProductIdRegister, productId) ||
      !readRegister(kManufacturerIdRegister, manufacturerId)) {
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
  if (!readRegister(reg, config) ||
      ((config & kEnableClosedLoop) &&
       !writeRegister(reg, config & ~kEnableClosedLoop))) {
    Serial.println(F("[E] EMC2302 could not select direct PWM mode"));
    return false;
  }

  const uint8_t shift = 2 * config_.channel;
  const uint8_t dividerRegister = kPwmDividerRegister + config_.channel * kFanRegisterStride;
  if (!writeRegisterField(kPwmBaseRegister,
                          0x03 << shift, config_.frequency.base << shift) ||
      !writeRegister(dividerRegister, config_.frequency.divider)) {
    Serial.printf("[E] EMC2302 could not set %u Hz PWM\n", unsigned(config_.frequency.hz));
    return false;
  }

  const uint8_t channelBit = 1U << config_.channel;
  const bool pushPull = config_.driveMode == Emc2302DriveMode::PushPull;
  // The polarity and output mode registers are shared by both channels.
  if (!writeRegisterField(kPwmPolarityRegister, channelBit, 0) ||
      !writeRegisterField(kPwmOutputConfigurationRegister,
                          channelBit, pushPull ? channelBit : 0)) {
    Serial.println(F("[E] EMC2302 could not configure PWM output mode"));
    return false;
  }

  Serial.printf("[I] EMC2302 output configured for active-high, %s direct PWM\n",
                pushPull ? "push-pull" : "open-drain");
  logStartupTachometer();
  ready_ = true;
  return true;
}

bool Emc2302FanDriver::update(uint8_t dutyCycle) {
  const uint8_t reg = kFanDriveRegister + config_.channel * kFanRegisterStride;
  return ready_ && writeRegister(reg, dutyCycle);
}
