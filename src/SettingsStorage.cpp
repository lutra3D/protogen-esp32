#include "SettingsStorage.hpp"

#include <ArduinoJson.h>
#include <FS.h>
#include <LittleFS.h>

static String animationPath(String path)
{
  if (path.endsWith(".gif"))
  {
    path.remove(path.length() - 4);
    path += ".anim";
  }
  return path;
}

SettingsStorage::SettingsStorage(EmotionState &emotionState,
                                 FanController &fanController,
                                 LedBrightnessController &brightnessController,
                                 EarController &earController)
    : emotionState_(emotionState),
      fanController_(fanController),
      brightnessController_(brightnessController),
      earController_(earController)
{
}

bool SettingsStorage::load()
{
  if (!LittleFS.exists(kSettingsPath))
  {
    earController_.applyEmotionEarGraphic(emotionState_.getCurrentEmotionDefinition());
    Serial.println(F("[I] No settings file found. Using defaults."));
    return true;
  }

  File file = LittleFS.open(kSettingsPath, FILE_READ);
  if (!file)
  {
    Serial.println(F("[E] Could not open settings file for reading."));
    return false;
  }

  JsonDocument document;
  const DeserializationError error = deserializeJson(document, file);
  file.close();

  if (error)
  {
    Serial.printf("[E] Failed to parse settings JSON: %s\n", error.c_str());
    return false;
  }

  if (document["emotions"].is<JsonArray>())
  {
    std::vector<EmotionDefinition> loadedEmotions;
    for (JsonObject emotionObject : document["emotions"].as<JsonArray>())
    {
      EmotionDefinition emotion;
      String emotionError;
      if (!emotion.deserialize(emotionObject, emotionError))
      {
        Serial.printf("[E] Invalid emotion in settings: %s\n", emotionError.c_str());
        return false;
      }
      emotion.path = animationPath(emotion.path);
      loadedEmotions.push_back(emotion);
    }
    emotionState_.seedEmotionDefinitions(loadedEmotions);
  }

  if (document["currentEmotion"].is<String>())
  {
    emotionState_.setCurrentEmotion(animationPath(document["currentEmotion"].as<String>()));
  }

  const JsonArrayConst savedFans = document["fans"].as<JsonArrayConst>();
  if (!savedFans.isNull())
  {
    for (size_t i = 0; i < fanController_.count() && i < savedFans.size(); ++i)
    {
      if (!fanController_.getFan(i)->deserialize(savedFans[i].as<JsonObjectConst>()))
        Serial.printf("[W] Could not restore duty cycle for fan %u\n", unsigned(i));
    }
  }
  else if (document["fan"].is<JsonObject>())
  {
    // Migrate settings written by the original and the first multi-fan versions.
    const JsonObjectConst legacyFan = document["fan"].as<JsonObjectConst>();
    if (!legacyFan["dutyCycle"].isNull() &&
        !fanController_.getFan(0)->deserialize(legacyFan))
    {
      Serial.println(F("[W] Could not restore duty cycle for fan 0"));
    }

    const JsonArrayConst extra = legacyFan["additionalDutyCycles"].as<JsonArrayConst>();
    for (size_t i = 1; i < fanController_.count() && i <= extra.size(); ++i)
    {
      const JsonVariantConst dutyCycle = extra[i - 1];
      if (!dutyCycle.is<int>() || !fanController_.setDutyCycle(dutyCycle.as<int>(), i))
        Serial.printf("[W] Could not restore duty cycle for fan %u\n", unsigned(i));
    }
  }

  if (document["brightness"].is<JsonObject>())
  {
    String earError;
    if (!brightnessController_.getLedBrightness().deserialize(document["brightness"].as<JsonObject>(), earError))
    {
      Serial.printf("[E] Invalid brightness settings: %s\n", earError.c_str());
      return false;
    }
  }

  earController_.applyEmotionEarGraphic(emotionState_.getCurrentEmotionDefinition());

  Serial.println(F("[I] Settings loaded."));
  return true;
}

bool SettingsStorage::save() const
{
  JsonDocument document;

  JsonObject brightnessObject = document["brightness"].to<JsonObject>();
  brightnessController_.getLedBrightness().serialize(brightnessObject);

  JsonArray emotionsArray = document["emotions"].to<JsonArray>();
  for (const auto &emotion : emotionState_.getEmotionDefinitions())
  {
    JsonObject emotionObject = emotionsArray.add<JsonObject>();
    emotion.serialize(emotionObject);
  }

  document["currentEmotion"] = emotionState_.getCurrentEmotion();

  JsonArray fans = document["fans"].to<JsonArray>();
  for (size_t i = 0; i < fanController_.count(); ++i)
  {
    fanController_.getFan(i)->serialize(fans.add<JsonObject>());
  }

  File file = LittleFS.open(kSettingsPath, FILE_WRITE);
  if (!file)
  {
    Serial.println(F("[E] Could not open settings file for writing."));
    return false;
  }

  if (serializeJson(document, file) == 0)
  {
    Serial.println(F("[E] Failed to write settings JSON."));
    file.close();
    return false;
  }

  file.close();
  Serial.println(F("[I] Settings saved."));
  return true;
}
