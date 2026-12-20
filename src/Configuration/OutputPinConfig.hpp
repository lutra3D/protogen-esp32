#ifndef OUTPUT_PIN_CONFIG_HPP
#define OUTPUT_PIN_CONFIG_HPP

#include <driver/gpio.h>

#include "config.hpp"

class OutputPinConfig {
public:
  static constexpr bool isOutput(int64_t pin) {
    return pin >= 0 && pin < GPIO_NUM_MAX && GPIO_IS_VALID_OUTPUT_GPIO(pin)
#ifdef CONFIG_IDF_TARGET_ESP32
        && (pin < 6 || pin > 11) // SPI flash on the ESP32 Dev Module
#endif
        ;
  }

  static constexpr bool isI2cPin(int64_t pin) {
    return pin == PIN_SDA || pin == PIN_SCL;
  }
};

#endif // OUTPUT_PIN_CONFIG_HPP
