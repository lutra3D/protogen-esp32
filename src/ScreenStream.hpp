#pragma once

#include <Arduino.h>
#include <memory>

class AnimationFaceDisplay;

class ScreenStream
{
public:
  using StateChanged = void (*)(bool active);
  ScreenStream(HardwareSerial &serial, AnimationFaceDisplay &display, StateChanged onStateChanged);
  void begin();

  // Returns whether the face is still showing USB input.
  bool update();

private:
  void handlePacket();
  void sendReply(unsigned sequence, const char *result);
  void stop();

  HardwareSerial &serial_;
  AnimationFaceDisplay &display_;
  std::unique_ptr<uint8_t[]> packet_;
  size_t capacity_ = 0;
  size_t received_ = 0;
  uint32_t lastFrameAt_ = 0;
  bool discarding_ = true;
  StateChanged onStateChanged_;
  bool active_ = false;
};
