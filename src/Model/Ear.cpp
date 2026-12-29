#include "Ear.hpp"

Ear::Ear() : color_(0, 0, 0) {}

void Ear::setColor(uint8_t red, uint8_t green, uint8_t blue) {
  setColor(Color(red, green, blue));
}

void Ear::setColor(const Color &color)
{
  color_ = color;
  mode_ = EarGraphicMode::Solid;
}

bool Ear::setColorFromHex(const String &hex) {
  if (!color_.setFromHex(hex)) {
    return false;
  }
  mode_ = EarGraphicMode::Solid;
  return true;
}

const Color &Ear::getColor() const {
  return color_;
}

String Ear::getColorHexString() const {
  return color_.toHexString();
}

bool Ear::setGradientFromHex(const String &fromHex, const String &toHex, float angle, float midpoint)
{
  if (!gradient_.setFromHex(fromHex, toHex, angle, midpoint))
  {
    return false;
  }
  mode_ = EarGraphicMode::Gradient;
  return true;
}

void Ear::setGradient(const Gradient &gradient)
{
  gradient_ = gradient;
  mode_ = EarGraphicMode::Gradient;
}

const Gradient &Ear::getGradient() const
{
  return gradient_;
}

void Ear::setPicture(const Picture &picture)
{
  picture_ = picture;
  mode_ = EarGraphicMode::Picture;
}

const Picture &Ear::getPicture() const
{
  return picture_;
}

EarGraphicMode Ear::getGraphicMode() const
{
  return mode_;
}

void Ear::serialize(JsonVariant json, const char *modeKey, const char *colorKey,
                    const char *pictureKey) const
{
  if (json.isNull())
  {
    return;
  }

  const char *mode = "solid";
  switch (mode_)
  {
  case EarGraphicMode::Solid:
    break;
  case EarGraphicMode::Gradient:
    mode = "gradient";
    break;
  case EarGraphicMode::Picture:
    mode = "gif";
    picture_.serialize(json[pictureKey].to<JsonObject>());
    break;
  }
  json[modeKey] = mode;
  json[colorKey] = getColorHexString();
  gradient_.serialize(json["gradient"].to<JsonObject>());
}

bool Ear::deserialize(const JsonObject &object, String &error, const char *modeKey,
                      const char *colorKey, const char *pictureKey)
{
  Ear parsed;
  if (object[colorKey].is<String>() && !parsed.setColorFromHex(object[colorKey].as<String>()))
  {
    error = String(F("Invalid hex string for '")) + colorKey + "'.";
    return false;
  }

  const auto gradient = object["gradient"].as<JsonObject>();
  if (!gradient.isNull() && !parsed.gradient_.deserialize(gradient, error))
  {
    return false;
  }

  const String mode = object[modeKey].as<String>();
  if (mode == "gradient")
  {
    parsed.mode_ = EarGraphicMode::Gradient;
  }
  else if (mode == "gif")
  {
    if (!parsed.picture_.deserialize(object[pictureKey].as<JsonObjectConst>(), error))
    {
      return false;
    }
    parsed.mode_ = EarGraphicMode::Picture;
  }

  *this = std::move(parsed);
  return true;
}
