#include "EmotionDefinition.hpp"

EmotionDefinition::EmotionDefinition(const String &name, const String &path, const Color &earColor,
                                     const Gradient &earGradient, ColorMode earColorMode)
    : name(name), path(path)
{
  // Retain both settings so either can be selected in the editor later.
  if (earColorMode == ColorMode::Gradient)
  {
    ear.setColor(earColor);
    ear.setGradient(earGradient);
  }
  else
  {
    ear.setGradient(earGradient);
    ear.setColor(earColor);
  }
}

void EmotionDefinition::serialize(JsonVariant object) const
{
  if (object.isNull()) return;

  object["name"] = name;
  object["path"] = path;
  ear.serialize(object, "earColorMode", "earColor", "earPicture");
}

bool EmotionDefinition::deserialize(JsonObjectConst object, String &error)
{
  if (!object["name"].is<String>())
  {
    error = F("Emotion 'name' is required and must be a string.");
    return false;
  }
  if (!object["path"].is<String>())
  {
    error = F("Emotion 'path' is required and must be a string.");
    return false;
  }

  name = object["name"].as<String>();
  path = object["path"].as<String>();
  return ear.deserialize(object, error, "earColorMode", "earColor", "earPicture");
}
