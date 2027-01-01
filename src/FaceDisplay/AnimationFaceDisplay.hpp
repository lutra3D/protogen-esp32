#pragma once

#include <Arduino.h>
#include <Graphics/Color.hpp>
#include <Graphics/AnimationPlayer.hpp>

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
  AnimationPlayer player_;
};
