#include "EarDisplayInit.hpp"

#include "Configuration/Fan/FanConfig.hpp"
#include "Configuration/OutputPinConfig.hpp"
#include "DisplayConfig.hpp"
#include "DisplayDefaults.hpp"
#include "EarController.hpp"

#if !defined(FACE_NEOPIXEL_OUT_L) || !defined(FACE_NEOPIXEL_OUT_R) || !defined(FACE_NEOPIXEL_PANEL_WIDTH) || !defined(FACE_NEOPIXEL_PANEL_HEIGHT)
#if defined(PANEL_RES_X) && defined(PANEL_RES_Y) && defined(PANEL_CHAIN)
#include "FaceDisplay/P3MatrixFaceDisplay.hpp"
#endif
#endif

#define DISPLAY_STRING_IMPL(value) #value
#define DISPLAY_STRING(value) DISPLAY_STRING_IMPL(value)
#define DISPLAY_ENTRY(n) \
  DisplayConfig(DISPLAY_STRING(Display_##n), DISPLAY_STRING(Display_##n##_Type), \
                Display_##n##_PIN, Display_##n##_Name, Display_##n##_CHAIN_LENGTH, \
                Display_##n##_Leds, Display_##n##_Radius)

constexpr const EarDisplayInit::Entries EarDisplayInit::configuredDisplays() {
  return {{
#if defined(Display_1) || defined(Display_2) || defined(Display_3) || defined(Display_4)
#if !defined(Display_1)
    {},
#elif !defined(Display_1_Type) || !defined(Display_1_PIN)
#pragma GCC warning "Display_1 needs Display_1_Type and Display_1_PIN. Skipping this display."
    {},
#else
    DISPLAY_ENTRY(1),
#endif
#if !defined(Display_2)
    {},
#elif !defined(Display_2_Type) || !defined(Display_2_PIN)
#pragma GCC warning "Display_2 needs Display_2_Type and Display_2_PIN. Skipping this display."
    {},
#else
    DISPLAY_ENTRY(2),
#endif
#if !defined(Display_3)
    {},
#elif !defined(Display_3_Type) || !defined(Display_3_PIN)
#pragma GCC warning "Display_3 needs Display_3_Type and Display_3_PIN. Skipping this display."
    {},
#else
    DISPLAY_ENTRY(3),
#endif
#if !defined(Display_4)
    {},
#elif !defined(Display_4_Type) || !defined(Display_4_PIN)
#pragma GCC warning "Display_4 needs Display_4_Type and Display_4_PIN. Skipping this display."
    {},
#else
    DISPLAY_ENTRY(4),
#endif
#elif defined(EAR_FULL_CIRCLE_MATRIX)
// Keep older config files and hardware profiles working.
#if EAR_FULL_CIRCLE_MATRIX
    DisplayConfig("NEOPIXEL", "FULL_CIRCLE", DATA_PIN_EARS, "Ears", 1, 0, 0.0),
#else
    DisplayConfig("NEOPIXEL", "HOLLOW_CIRCLE", DATA_PIN_EARS, "Ears", 1, EAR_RING_LED_COUNT, EAR_RING_RADIUS),
#endif
#endif
  }};
}

#undef DISPLAY_ENTRY
#undef DISPLAY_STRING
#undef DISPLAY_STRING_IMPL

constexpr bool EarDisplayInit::isPeripheralPin(int64_t pin) {
  return FanConfig::usesEsp32Pin(pin) || OutputPinConfig::isI2cPin(pin)
#if !defined(ARDUINO_USB_CDC_ON_BOOT) || !ARDUINO_USB_CDC_ON_BOOT
      || pin == TX || pin == RX
#endif
#if defined(FACE_NEOPIXEL_OUT_L) && defined(FACE_NEOPIXEL_OUT_R) && defined(FACE_NEOPIXEL_PANEL_WIDTH) && defined(FACE_NEOPIXEL_PANEL_HEIGHT)
      || pin == FACE_NEOPIXEL_OUT_L || pin == FACE_NEOPIXEL_OUT_R
#elif defined(PANEL_RES_X) && defined(PANEL_RES_Y) && defined(PANEL_CHAIN)
      || pin == R1_PIN_DEFAULT || pin == G1_PIN_DEFAULT || pin == B1_PIN_DEFAULT
      || pin == R2_PIN_DEFAULT || pin == G2_PIN_DEFAULT || pin == B2_PIN_DEFAULT
      || pin == A_PIN_DEFAULT || pin == B_PIN_DEFAULT || pin == C_PIN_DEFAULT || pin == D_PIN_DEFAULT
      || pin == P3MatrixFaceDisplay::addressEPin
      || pin == LAT_PIN_DEFAULT || pin == OE_PIN_DEFAULT || pin == CLK_PIN_DEFAULT
#endif
      ;
}

constexpr bool EarDisplayInit::validChainLength(const DisplayConfig &config) {
  return config.ledsPerPanel() > 0 && config.chainLength() > 0 &&
         config.chainLength() <= EarController::maxLedsPerOutput / config.ledsPerPanel();
}

constexpr bool EarDisplayInit::usesPin(const DisplayConfig &config, int64_t pin) {
  return config.enabled() && config.driver() == DisplayDriverType::NeoPixel &&
         config.layout() != DisplayLayout::Invalid && config.pin() == pin &&
         config.validGeometry() && validChainLength(config);
}

constexpr bool EarDisplayInit::earlierDisplayUsesPin(size_t index, int64_t pin) {
  return index > 0 && (usesPin(configuredDisplays()[index - 1], pin) ||
                       earlierDisplayUsesPin(index - 1, pin));
}

#pragma GCC diagnostic push
#pragma GCC diagnostic warning "-Wdeprecated-declarations"
template<size_t Index>
void EarDisplayInit::registerDisplay(EarController &controller) {
  constexpr auto config = configuredDisplays()[Index];
  constexpr bool enabled = config.enabled();
  constexpr bool isNeoPixel = config.driver() == DisplayDriverType::NeoPixel;
  constexpr bool layoutKnown = isNeoPixel && config.layout() != DisplayLayout::Invalid;
  constexpr bool geometryValid = config.validGeometry();

  const bool driverOk = checkDriver(std::integral_constant<bool, !enabled || isNeoPixel>{});
  const bool layoutOk = checkLayout(std::integral_constant<bool, !enabled || !isNeoPixel || layoutKnown>{});
  const bool pinOk = checkPin(std::integral_constant<bool, !enabled || OutputPinConfig::isOutput(config.pin())>{});
  const bool peripheralOk = checkPeripheral(std::integral_constant<bool, !enabled || !isPeripheralPin(config.pin())>{});
  const bool duplicateOk = checkDuplicate(std::integral_constant<bool, !enabled || !earlierDisplayUsesPin(Index, config.pin())>{});
  const bool geometryOk = checkGeometry(std::integral_constant<bool, !enabled || !layoutKnown || geometryValid>{});
  const bool chainOk = checkChain(std::integral_constant<bool, !enabled || !layoutKnown || !geometryValid || validChainLength(config)>{});
  checkUnusedGeometry(std::integral_constant<bool, !enabled || !layoutKnown ||
                      config.layout() == DisplayLayout::HollowCircle || !config.hasGeometryOptions()>{});

  if (!enabled || !driverOk || !layoutOk || !pinOk || !peripheralOk || !duplicateOk || !geometryOk || !chainOk) {
    return;
  }

  auto layout = config.createLayout();
  if (layout) {
    controller.addDisplay(std::move(layout), config.pin(), config.chainLength(), config.name());
  }
}
#pragma GCC diagnostic pop

void EarDisplayInit::initialize(EarController &controller) {
  registerDisplay<0>(controller);
  registerDisplay<1>(controller);
  registerDisplay<2>(controller);
  registerDisplay<3>(controller);
}
