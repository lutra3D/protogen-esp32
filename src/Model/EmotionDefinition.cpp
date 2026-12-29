#include "EmotionDefinition.hpp"

EmotionDefinition::EmotionDefinition(const String &name, const String &path, const Color &color)
    : name(name), path(path)
{
    ear.setColor(color);
}

EmotionDefinition::EmotionDefinition(const String &name, const String &path, const Gradient &gradient)
    : name(name), path(path)
{
    ear.setGradient(gradient);
}

void EmotionDefinition::serialize(JsonVariant object) const
{
    if (object.isNull())
    {
        return;
    }

    object["name"] = name;
    object["path"] = path;
    ear.serialize(object, "earColorMode", "earColor", "earPicture");
}

bool EmotionDefinition::deserialize(const JsonObject &object, String &error)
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

    if (!ear.deserialize(object, error, "earColorMode", "earColor", "earPicture"))
    {
        return false;
    }

    name = object["name"].as<String>();
    path = object["path"].as<String>();
    return true;
}

bool EmotionDefinition::readEarPictureMetadata(String &error)
{
    if (ear.getGraphicMode() != EarGraphicMode::Picture)
    {
        return true;
    }

    Picture picture = ear.getPicture();
    if (!picture.readGifMetadata(error))
    {
        return false;
    }
    ear.setPicture(picture);
    return true;
}
