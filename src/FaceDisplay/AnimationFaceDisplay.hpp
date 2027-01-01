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
  uint16_t width() const { return width_; }
  uint16_t height() const { return height_; }
  void playEmotion(const String &path);
  void showScreenFrame(const uint8_t *pixels, bool runLengthEncoded);
  void endScreenStream();

protected:
  AnimationFaceDisplay(uint16_t width, uint16_t height) : width_(width), height_(height) {}
  virtual void drawPixel(int x, int y, Color color) = 0;
  virtual void afterFrameRendered() {}
  virtual void beforeFrameRendered() {}

private:
  AnimationPlayer player_;
  const uint16_t width_;
  const uint16_t height_;
};
