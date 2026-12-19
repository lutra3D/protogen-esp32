#include "EarDisplayInit.hpp"

#include <cfloat>
#include <driver/gpio.h>
#include <type_traits>

#include "EarController.hpp"
#include "Graphics/FullCircleMatrixDisplay.hpp"
#include "Graphics/HollowCircleDisplay.hpp"
#include "Graphics/SnakeMatrixDisplay.hpp"
#include "FanConfig.hpp"

#if !defined(FACE_NEOPIXEL_OUT_L) || !defined(FACE_NEOPIXEL_OUT_R) || !defined(FACE_NEOPIXEL_PANEL_WIDTH) || !defined(FACE_NEOPIXEL_PANEL_HEIGHT)
#if defined(PANEL_RES_X) && defined(PANEL_RES_Y) && defined(PANEL_CHAIN)
#include "FaceDisplay/P3MatrixFaceDisplay.hpp"
#endif
#endif

namespace
{
enum class Layout
{
  Invalid,
  HollowCircle,
  FullCircle,
  SnakeMatrix,
};

constexpr Layout parseLayout(const char *type)
{
  return __builtin_strcmp(type, "HOLLOW_CIRCLE") == 0 ? Layout::HollowCircle
       : __builtin_strcmp(type, "FULL_CIRCLE") == 0 ||
         __builtin_strcmp(type, "FULL_CIRCLE_80") == 0 ? Layout::FullCircle
       : __builtin_strcmp(type, "MATRIX_SNAKE_16X16") == 0 ? Layout::SnakeMatrix
       : Layout::Invalid;
}

struct DisplayConfig
{
  const char *name;
  bool isNeoPixel;
  Layout layout;
  int64_t pin;
  int64_t chainLength;
  int64_t ledsPerCircle;
  double radius;

  constexpr bool enabled() const { return name != nullptr; }
  constexpr int64_t ledsPerPanel() const
  {
    return layout == Layout::HollowCircle ? ledsPerCircle
         : layout == Layout::FullCircle ? FullCircleMatrixDisplay::ledCount
         : layout == Layout::SnakeMatrix ? SnakeMatrixDisplay::ledCount
         : 0;
  }
};

#define DISPLAY_STRING_IMPL(value) #value
#define DISPLAY_STRING(value) DISPLAY_STRING_IMPL(value)
#define DISPLAY_CONFIG(driver, type, pin, name, chainLength, leds, radius) \
  {name, __builtin_strcmp(DISPLAY_STRING(driver), "NEOPIXEL") == 0, \
   parseLayout(DISPLAY_STRING(type)), pin, chainLength, leds, radius}

#if defined(Display_1) || defined(Display_2) || defined(Display_3) || defined(Display_4)
constexpr DisplayConfig configuredDisplays[] = {
#if !defined(Display_1)
  {},
#elif !defined(Display_1_Type) || !defined(Display_1_PIN)
#pragma GCC warning "Display_1 needs Display_1_Type and Display_1_PIN. Skipping this display."
  {},
#else
  DISPLAY_CONFIG(Display_1, Display_1_Type, Display_1_PIN,
#ifdef Display_1_Name
                 Display_1_Name,
#else
                 "Display 1",
#endif
#if defined(Display_1_CHAIN_LENGTH)
                 Display_1_CHAIN_LENGTH,
#elif defined(Display_1_CHAIN_LENGHT)
                 Display_1_CHAIN_LENGHT,
#else
                 1,
#endif
#ifdef Display_1_Leds
                 Display_1_Leds,
#else
                 0,
#endif
#ifdef Display_1_Radius
                 Display_1_Radius),
#else
                 0.0f),
#endif
#endif
#if !defined(Display_2)
  {},
#elif !defined(Display_2_Type) || !defined(Display_2_PIN)
#pragma GCC warning "Display_2 needs Display_2_Type and Display_2_PIN. Skipping this display."
  {},
#else
  DISPLAY_CONFIG(Display_2, Display_2_Type, Display_2_PIN,
#ifdef Display_2_Name
                 Display_2_Name,
#else
                 "Display 2",
#endif
#if defined(Display_2_CHAIN_LENGTH)
                 Display_2_CHAIN_LENGTH,
#elif defined(Display_2_CHAIN_LENGHT)
                 Display_2_CHAIN_LENGHT,
#else
                 1,
#endif
#ifdef Display_2_Leds
                 Display_2_Leds,
#else
                 0,
#endif
#ifdef Display_2_Radius
                 Display_2_Radius),
#else
                 0.0f),
#endif
#endif
#if !defined(Display_3)
  {},
#elif !defined(Display_3_Type) || !defined(Display_3_PIN)
#pragma GCC warning "Display_3 needs Display_3_Type and Display_3_PIN. Skipping this display."
  {},
#else
  DISPLAY_CONFIG(Display_3, Display_3_Type, Display_3_PIN,
#ifdef Display_3_Name
                 Display_3_Name,
#else
                 "Display 3",
#endif
#if defined(Display_3_CHAIN_LENGTH)
                 Display_3_CHAIN_LENGTH,
#elif defined(Display_3_CHAIN_LENGHT)
                 Display_3_CHAIN_LENGHT,
#else
                 1,
#endif
#ifdef Display_3_Leds
                 Display_3_Leds,
#else
                 0,
#endif
#ifdef Display_3_Radius
                 Display_3_Radius),
#else
                 0.0f),
#endif
#endif
#if !defined(Display_4)
  {},
#elif !defined(Display_4_Type) || !defined(Display_4_PIN)
#pragma GCC warning "Display_4 needs Display_4_Type and Display_4_PIN. Skipping this display."
  {},
#else
  DISPLAY_CONFIG(Display_4, Display_4_Type, Display_4_PIN,
#ifdef Display_4_Name
                 Display_4_Name,
#else
                 "Display 4",
#endif
#if defined(Display_4_CHAIN_LENGTH)
                 Display_4_CHAIN_LENGTH,
#elif defined(Display_4_CHAIN_LENGHT)
                 Display_4_CHAIN_LENGHT,
#else
                 1,
#endif
#ifdef Display_4_Leds
                 Display_4_Leds,
#else
                 0,
#endif
#ifdef Display_4_Radius
                 Display_4_Radius),
#else
                 0.0f),
#endif
#endif
};
#elif defined(EAR_FULL_CIRCLE_MATRIX)
// Keep older config files and hardware profiles working.
constexpr DisplayConfig configuredDisplays[] = {
#if EAR_FULL_CIRCLE_MATRIX
  {"Ears", true, Layout::FullCircle, DATA_PIN_EARS, 1, 0, 0.0f},
#else
  {"Ears", true, Layout::HollowCircle, DATA_PIN_EARS, 1, EAR_RING_LED_COUNT, EAR_RING_RADIUS},
#endif
};
#else
constexpr DisplayConfig configuredDisplays[] = {{}};
#endif

constexpr bool isOutputPin(int64_t pin)
{
  return pin >= 0 && pin < GPIO_NUM_MAX && GPIO_IS_VALID_OUTPUT_GPIO(pin)
#ifdef CONFIG_IDF_TARGET_ESP32
      && (pin < 6 || pin > 11) // SPI flash on the ESP32 Dev Module
#endif
      ;
}

constexpr bool isPeripheralPin(int64_t pin)
{
  return !FanConfig::freePin(pin, FanConfig::count) || pin == PIN_SDA || pin == PIN_SCL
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

constexpr bool validGeometry(const DisplayConfig &config)
{
  return config.layout != Layout::HollowCircle ||
         (config.ledsPerCircle > 0 && config.radius > 0.0f && config.radius <= FLT_MAX);
}

constexpr bool validChainLength(const DisplayConfig &config)
{
  return config.ledsPerPanel() > 0 && config.chainLength > 0 &&
         config.chainLength <= EarController::maxLedsPerOutput / config.ledsPerPanel();
}

constexpr bool usesPin(const DisplayConfig &config, int64_t pin)
{
  return config.enabled() && config.isNeoPixel && config.layout != Layout::Invalid &&
         config.pin == pin && validGeometry(config) && validChainLength(config);
}

constexpr bool earlierDisplayUsesPin(size_t index, int64_t pin)
{
  return index > 0 && (usesPin(configuredDisplays[index - 1], pin) || earlierDisplayUsesPin(index - 1, pin));
}

// Select the deprecated overload only for invalid constexpr options. This allows
// diagnostics for typed config values such as radii and GPIO constants.
#pragma GCC diagnostic push
#pragma GCC diagnostic warning "-Wdeprecated-declarations"
#define DISPLAY_CHECK(name, message) \
  constexpr bool name(std::true_type) { return true; } \
  [[deprecated(message)]] constexpr bool name(std::false_type) { return false; }

DISPLAY_CHECK(checkDriver, "Display_N must be NEOPIXEL. Skipping this display.")
DISPLAY_CHECK(checkLayout, "Display_N_Type must be HOLLOW_CIRCLE, FULL_CIRCLE or MATRIX_SNAKE_16X16. Skipping this display.")
DISPLAY_CHECK(checkPin, "Display_N_PIN must be an available output GPIO. Skipping this display.")
DISPLAY_CHECK(checkPeripheral, "Display_N_PIN is in use by the fan, I2C, serial console or face display. Skipping this display.")
DISPLAY_CHECK(checkDuplicate, "Display_N_PIN duplicates an earlier display GPIO. Skipping this display.")
DISPLAY_CHECK(checkGeometry, "HOLLOW_CIRCLE requires positive Display_N_Leds and Display_N_Radius. Skipping this display.")
DISPLAY_CHECK(checkChain, "Display_N_CHAIN_LENGTH must be positive and fit the NeoPixel buffer. Skipping this display.")
DISPLAY_CHECK(checkUnusedGeometry, "Display_N_Leds and Display_N_Radius only apply to HOLLOW_CIRCLE. Ignoring these options.")
#undef DISPLAY_CHECK

template <size_t Slot>
void registerDisplay(EarController &controller)
{
  constexpr auto config = configuredDisplays[Slot - 1];
  constexpr bool enabled = config.enabled();
  constexpr bool layoutKnown = config.isNeoPixel && config.layout != Layout::Invalid;
  constexpr bool geometryValid = validGeometry(config);
  const bool driverOk = checkDriver(std::integral_constant<bool, !enabled || config.isNeoPixel>{});
  const bool layoutOk = checkLayout(std::integral_constant<bool, !enabled || !config.isNeoPixel || layoutKnown>{});
  const bool pinOk = checkPin(std::integral_constant<bool, !enabled || isOutputPin(config.pin)>{});
  const bool peripheralOk = checkPeripheral(std::integral_constant<bool, !enabled || !isPeripheralPin(config.pin)>{});
  const bool duplicateOk = checkDuplicate(std::integral_constant<bool, !enabled || !earlierDisplayUsesPin(Slot - 1, config.pin)>{});
  const bool geometryOk = checkGeometry(std::integral_constant<bool, !enabled || !layoutKnown || geometryValid>{});
  const bool chainOk = checkChain(std::integral_constant<bool, !enabled || !layoutKnown || !geometryValid || validChainLength(config)>{});
  checkUnusedGeometry(std::integral_constant<bool, !enabled || !layoutKnown || config.layout == Layout::HollowCircle ||
                                                   (config.ledsPerCircle == 0 && config.radius == 0.0f)>{});

  if (!enabled || !driverOk || !layoutOk || !pinOk || !peripheralOk || !duplicateOk || !geometryOk || !chainOk)
  {
    return;
  }

  std::unique_ptr<const RasterDisplay> layout;
  switch (config.layout)
  {
    case Layout::HollowCircle:
      layout.reset(new HollowCircleDisplay(config.ledsPerCircle, config.radius));
      break;
    case Layout::FullCircle:
      layout.reset(new FullCircleMatrixDisplay());
      break;
    case Layout::SnakeMatrix:
      layout.reset(new SnakeMatrixDisplay());
      break;
    case Layout::Invalid:
      return;
  }

  controller.addDisplay(std::move(layout), config.pin, config.chainLength, config.name);
}

template <size_t Slots>
void registerDisplays(EarController &controller)
{
  registerDisplays<Slots - 1>(controller);
  registerDisplay<Slots>(controller);
}

template <>
void registerDisplays<0>(EarController &) {}
#pragma GCC diagnostic pop
} // namespace

void initializeEarDisplays(EarController &controller)
{
  registerDisplays<sizeof(configuredDisplays) / sizeof(configuredDisplays[0])>(controller);
}
