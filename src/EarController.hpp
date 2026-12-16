#ifndef EAR_CONTROLLER_HPP
#define EAR_CONTROLLER_HPP

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

#include "Graphics/CircleDisplay.hpp"
#include "LedBrightnessController.hpp"
#include "Model/Ear.hpp"
#include "Model/EmotionDefinition.hpp"

class EarController {
public:
  EarController(const CircleDisplay &display, uint8_t dataPin, LedBrightnessController &brightnessController);

  bool begin();
  void setColor(Color color);
  void setGradient(Gradient gradient);
  void applyEmotionEarColor(const EmotionDefinition *emotion);
  Ear &getEar();
  void update();

private:
  const uint16_t ledCount_;
  Adafruit_NeoPixel earLeds_;
  Ear ear_;
  const CircleDisplay &display_;
  LedBrightnessController &brightnessController_;
};

#endif // EAR_CONTROLLER_HPP
