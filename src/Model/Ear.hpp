#ifndef EAR_HPP
#define EAR_HPP

#include <ArduinoJson.h>

#include "../Graphics/Color.hpp"
#include "../Graphics/Gradient.hpp"
#include "../Graphics/Picture.hpp"

enum class EarGraphicMode
{
  Solid,
  Gradient,
  Picture,
};

class Ear {
public:
  Ear();

  void setColor(uint8_t red, uint8_t green, uint8_t blue);
  void setColor(const Color &color);
  bool setColorFromHex(const String &hex);
  const Color &getColor() const;
  String getColorHexString() const;
  bool setGradientFromHex(const String &fromHex, const String &toHex, float angle, float midpoint);
  void setGradient(const Gradient &gradient);
  const Gradient &getGradient() const;
  void setPicture(const Picture &picture);
  const Picture &getPicture() const;
  EarGraphicMode getGraphicMode() const;

  void serialize(JsonVariant json, const char *modeKey = "mode", const char *colorKey = "color",
                 const char *pictureKey = "picture") const;
  bool deserialize(const JsonObject &object, String &error, const char *modeKey = "mode",
                   const char *colorKey = "color", const char *pictureKey = "picture");

private:
  Color color_;
  Gradient gradient_;
  Picture picture_;
  EarGraphicMode mode_ = EarGraphicMode::Solid;
};

#endif
