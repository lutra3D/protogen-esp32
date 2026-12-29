#ifndef EAR_HPP
#define EAR_HPP

#include "../Graphics/Gradient.hpp"
#include "../Graphics/Picture.hpp"

class Ear
{
public:
  Ear();

  void setColor(uint8_t red, uint8_t green, uint8_t blue);
  void setColor(const Color &color);
  bool setColorFromHex(const String &hex);
  void setGradient(const Gradient &gradient);
  bool setGradientFromHex(const String &fromHex, const String &toHex, float angle, float midpoint);
  void setPicture(const Picture &picture);
  const Color &getColor() const { return color_; }
  String getColorHexString() const { return color_.toHexString(); }
  const Gradient &getGradient() const { return gradient_; }
  const Picture &getPicture() const { return picture_; }
  ColorMode getColorMode() const { return colorMode_; }

  void serialize(JsonVariant json, const char *modeKey = "mode", const char *colorKey = "color",
                 const char *pictureKey = "picture") const;
  bool deserialize(JsonObjectConst json, String &error, const char *modeKey = "mode",
                   const char *colorKey = "color", const char *pictureKey = "picture");

private:
  Color color_;
  Gradient gradient_;
  Picture picture_;
  ColorMode colorMode_;
};

#endif
