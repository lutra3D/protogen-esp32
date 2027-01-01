#include "Ear.hpp"

Ear::Ear() : color_(0, 0, 0), colorMode_(ColorMode::Solid) {}

void Ear::setColor(uint8_t red, uint8_t green, uint8_t blue)
{
  setColor(Color(red, green, blue));
}

void Ear::setColor(const Color &color)
{
  color_ = color;
  colorMode_ = ColorMode::Solid;
}

bool Ear::setColorFromHex(const String &hex)
{
  if (!color_.setFromHex(hex)) return false;
  colorMode_ = ColorMode::Solid;
  return true;
}

void Ear::setGradient(const Gradient &gradient)
{
  gradient_ = gradient;
  colorMode_ = ColorMode::Gradient;
}

bool Ear::setGradientFromHex(const String &fromHex, const String &toHex, float angle, float midpoint)
{
  Gradient gradient;
  if (!gradient.setFromHex(fromHex, toHex, angle, midpoint)) return false;
  setGradient(gradient);
  return true;
}

void Ear::setPicture(const Picture &picture)
{
  picture_ = picture;
  colorMode_ = ColorMode::Animation;
}

void Ear::serialize(JsonVariant json, const char *modeKey, const char *colorKey, const char *pictureKey) const
{
  if (json.isNull()) return;

  const char *mode = "solid";
  if (colorMode_ == ColorMode::Gradient) mode = "gradient";
  if (colorMode_ == ColorMode::Animation)
  {
    mode = "animation";
    picture_.serialize(json[pictureKey].to<JsonObject>());
  }

  json[modeKey] = mode;
  json[colorKey] = getColorHexString();
  gradient_.serialize(json["gradient"].to<JsonObject>());
}

bool Ear::deserialize(JsonObjectConst json, String &error,
                      const char *modeKey, const char *colorKey, const char *pictureKey)
{
  Ear ear;
  if (json[colorKey].is<String>() && !ear.setColorFromHex(json[colorKey].as<String>()))
  {
    error = F("Invalid ear color hex string.");
    return false;
  }

  if (json["gradient"].is<JsonObjectConst>() &&
      !ear.gradient_.deserialize(json["gradient"].as<JsonObjectConst>(), error))
  {
    return false;
  }

  const String mode = json[modeKey].as<String>();
  if (mode == "gradient") ear.colorMode_ = ColorMode::Gradient;
  if (mode == "animation")
  {
    if (!ear.picture_.deserialize(json[pictureKey].as<JsonObjectConst>(), error)) return false;
    ear.colorMode_ = ColorMode::Animation;
  }

  *this = std::move(ear);
  return true;
}
