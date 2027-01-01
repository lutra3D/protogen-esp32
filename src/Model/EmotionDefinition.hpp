#ifndef EMOTIONDEFINITION_HPP
#define EMOTIONDEFINITION_HPP

#include "Ear.hpp"

struct EmotionDefinition
{
  String name;
  String path;
  Ear ear;

  EmotionDefinition() = default;
  EmotionDefinition(const String &name, const String &path, const Color &earColor,
                    const Gradient &earGradient, ColorMode earColorMode);
  void serialize(JsonVariant json) const;
  bool deserialize(JsonObjectConst object, String &error);
};

#endif // EMOTIONDEFINITION_HPP
