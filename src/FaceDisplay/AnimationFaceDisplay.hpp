#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <Graphics/Color.hpp>
#include "AnimationStream.hpp"

class AnimationFaceDisplay
{
public:
  virtual ~AnimationFaceDisplay() = default;
  virtual bool begin() = 0;
  virtual bool displayReady() const = 0;
  void playEmotion(const String &path);

protected:
  virtual void drawPixel(int x, int y, Color color) = 0;
  virtual void afterFrameRendered() {}
  virtual void beforeFrameRendered() {}

private:
  File file_;
  AnimationStream stream_;
  String path_;
  uint32_t started_ = 0;
  uint32_t delayMs_ = 0;
};
