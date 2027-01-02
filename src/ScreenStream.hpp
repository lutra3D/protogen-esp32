#pragma once

#include <Arduino.h>
#include <functional>
#include <memory>
#include <vector>
#include "ScreenFrameQueue.hpp"
#include "StreamingState.hpp"

class AnimationFaceDisplay;

class ScreenStream
{
public:
  ScreenStream(HardwareSerial &serial, AnimationFaceDisplay &display);
  void begin();
  void startReceiving();
  void addStateListener(std::function<void(StreamingState)> listener);

  // Returns whether the face is still showing USB input.
  bool update();

private:
  void readPackets();
  void handlePacket();
  void sendReply(unsigned sequence, const char *result);
  void setState(StreamingState state);
  void stop();

  HardwareSerial &serial_;
  AnimationFaceDisplay &display_;
  ScreenFrameQueue frames_;
  std::vector<std::function<void(StreamingState)>> stateListeners_;
  std::unique_ptr<uint8_t[]> packet_;
  size_t capacity_ = 0;
  size_t received_ = 0;
  uint32_t lastFrameAt_ = 0;
  bool discarding_ = true;
  StreamingState state_ = StreamingState::Finished;
};
