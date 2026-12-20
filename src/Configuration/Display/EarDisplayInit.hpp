#ifndef EAR_DISPLAY_INIT_HPP
#define EAR_DISPLAY_INIT_HPP

#include <array>
#include <stddef.h>
#include <stdint.h>
#include <type_traits>

class DisplayConfig;
class EarController;

class EarDisplayInit {
public:
  static void initialize(EarController &controller);

private:
  static constexpr size_t kMaxDisplays = 4;
  using Entries = std::array<DisplayConfig, kMaxDisplays>;

  static constexpr const Entries configuredDisplays();
  static constexpr bool isPeripheralPin(int64_t pin);
  static constexpr bool validChainLength(const DisplayConfig &config);
  static constexpr bool usesPin(const DisplayConfig &config, int64_t pin);
  static constexpr bool earlierDisplayUsesPin(size_t index, int64_t pin);

  template<size_t Index>
  static void registerDisplay(EarController &controller);

  // The false overload emits a warning only when a configured value is invalid.
#define DISPLAY_CHECK(name, message) \
  static constexpr bool name(std::true_type) { return true; } \
  [[deprecated(message)]] static constexpr bool name(std::false_type) { return false; }

DISPLAY_CHECK(checkDriver, "Display_N must be NEOPIXEL. Skipping this display.")
DISPLAY_CHECK(checkLayout, "Display_N_Type must be HOLLOW_CIRCLE, FULL_CIRCLE or MATRIX_SNAKE_16X16. Skipping this display.")
DISPLAY_CHECK(checkPin, "Display_N_PIN must be an available output GPIO. Skipping this display.")
DISPLAY_CHECK(checkPeripheral, "Display_N_PIN is in use by the fan, I2C, serial console or face display. Skipping this display.")
DISPLAY_CHECK(checkDuplicate, "Display_N_PIN duplicates an earlier display GPIO. Skipping this display.")
DISPLAY_CHECK(checkGeometry, "HOLLOW_CIRCLE requires positive Display_N_Leds and Display_N_Radius. Skipping this display.")
DISPLAY_CHECK(checkChain, "Display_N_CHAIN_LENGTH must be positive and fit the NeoPixel buffer. Skipping this display.")
DISPLAY_CHECK(checkUnusedGeometry, "Display_N_Leds and Display_N_Radius only apply to HOLLOW_CIRCLE. Ignoring these options.")
#undef DISPLAY_CHECK
};

#endif // EAR_DISPLAY_INIT_HPP
