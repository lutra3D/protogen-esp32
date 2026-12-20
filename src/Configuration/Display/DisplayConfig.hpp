#ifndef DISPLAY_CONFIG_HPP
#define DISPLAY_CONFIG_HPP

#include <cfloat>
#include <memory>
#include <stdint.h>

#include "DisplayDriverType.hpp"
#include "DisplayLayout.hpp"
#include "Graphics/FullCircleMatrixDisplay.hpp"
#include "Graphics/SnakeMatrixDisplay.hpp"

class DisplayConfig {
public:
  constexpr DisplayConfig() = default;

  constexpr DisplayConfig(const char *driver, const char *type, int64_t pin, const char *name,
                          int64_t chainLength, int64_t ledsPerCircle, double radius)
      : name_(name), driver_(parseDriver(driver)), layout_(parseLayout(type)), pin_(pin),
        chainLength_(chainLength), ledsPerCircle_(ledsPerCircle), radius_(radius) {}

  constexpr bool enabled() const { return name_ != nullptr; }
  constexpr const char *name() const { return name_; }
  constexpr DisplayDriverType driver() const { return driver_; }
  constexpr DisplayLayout layout() const { return layout_; }
  constexpr int64_t pin() const { return pin_; }
  constexpr int64_t chainLength() const { return chainLength_; }

  constexpr bool hasGeometryOptions() const { return ledsPerCircle_ != 0 || radius_ != 0.0; }
  constexpr bool validGeometry() const {
    return layout_ != DisplayLayout::HollowCircle ||
           (ledsPerCircle_ > 0 && radius_ > 0.0 && radius_ <= FLT_MAX);
  }

  constexpr int64_t ledsPerPanel() const {
    return layout_ == DisplayLayout::HollowCircle ? ledsPerCircle_
         : layout_ == DisplayLayout::FullCircle ? FullCircleMatrixDisplay::ledCount
         : layout_ == DisplayLayout::SnakeMatrix ? SnakeMatrixDisplay::ledCount
         : 0;
  }

  std::unique_ptr<const RasterDisplay> createLayout() const;

private:
  static constexpr DisplayDriverType parseDriver(const char *driver) {
    return __builtin_strcmp(driver, "NEOPIXEL") == 0 ? DisplayDriverType::NeoPixel
                                                     : DisplayDriverType::Invalid;
  }

  static constexpr DisplayLayout parseLayout(const char *type) {
    return __builtin_strcmp(type, "HOLLOW_CIRCLE") == 0 ? DisplayLayout::HollowCircle
         : __builtin_strcmp(type, "FULL_CIRCLE") == 0 ||
           __builtin_strcmp(type, "FULL_CIRCLE_80") == 0 ? DisplayLayout::FullCircle
         : __builtin_strcmp(type, "MATRIX_SNAKE_16X16") == 0 ? DisplayLayout::SnakeMatrix
         : DisplayLayout::Invalid;
  }

  const char *name_ = nullptr;
  DisplayDriverType driver_ = DisplayDriverType::Invalid;
  DisplayLayout layout_ = DisplayLayout::Invalid;
  int64_t pin_ = 0;
  int64_t chainLength_ = 0;
  int64_t ledsPerCircle_ = 0;
  double radius_ = 0.0;
};

#endif // DISPLAY_CONFIG_HPP
