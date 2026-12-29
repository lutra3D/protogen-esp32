#ifndef EMOTIONDEFINITION_HPP
#define EMOTIONDEFINITION_HPP

#include "Ear.hpp"

struct EmotionDefinition {
    String name;
    String path;
    Ear ear;

    EmotionDefinition() = default;
    EmotionDefinition(const String &name, const String &path, const Color &color);
    EmotionDefinition(const String &name, const String &path, const Gradient &gradient);
    void serialize(JsonVariant json) const;
    bool deserialize(const JsonObject &object, String &error);
    bool readEarPictureMetadata(String &error);
};

#endif // EMOTIONDEFINITION_HPP
