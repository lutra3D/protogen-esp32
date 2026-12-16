#ifndef GRADIENT_HPP
#define GRADIENT_HPP

#include <ArduinoJson.h>
#include <functional>

#include "Color.hpp"
#include "RasterDisplay.hpp"

struct Gradient
{
  Color from;
  Color to;
  float angle = 0.0f; 
  float midpoint = 0.5f;

public:
  explicit Gradient();
  Gradient(const Color &from, const Color &to, float angle, float midpoint);
  bool setFromHex(const String &fromHex, const String &toHex, float angle, float midpoint);
  void rasterize(const RasterDisplay &display, const std::function<void(uint16_t, Color)> &writePixel) const;
  void serialize(JsonVariant gradientJson) const;
  bool deserialize(const JsonObject &obj, String &error);

private:
  float clampUnit(float value) const;
  uint8_t interpolateComponent(uint8_t from, uint8_t to, float factor) const;
  Color blendAt(float position) const;
};

enum class ColorMode
{
  Solid,
  Gradient,
};

#endif // GRADIENT_HPP
