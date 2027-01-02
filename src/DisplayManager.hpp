#ifndef DISPLAY_MANAGER_HPP
#define DISPLAY_MANAGER_HPP

#include "StreamingListener.hpp"
#include <Adafruit_GFX.h>
#include <Adafruit_SH1106.h>
#include <Arduino.h>

#include "LedBrightnessController.hpp"
#include "EmotionState.hpp"
#include "FanController.hpp"
#include "SystemPowerController.hpp"

class DisplayManager : public StreamingListener {
public:
  DisplayManager(uint8_t sdaPin, uint8_t sclPin, EmotionState &emotionState,
                 FanController &fanController, LedBrightnessController &brightnessController,
                 SystemPowerController &systemPowerController);

  void begin();
  void onStreamingChanged(bool active) override;
  void update();

private:
  bool streaming_ = false;
    void renderStatus();
    void DrawIconLine(const uint8_t lineOffsetPx, const uint8_t iconSize, const uint8_t textOffsetLeft);
    String formatEarInfo() const;
    String formatFanInfo() const;
    String formatSystemPowerInfo();
    void DrawIconLine(const uint8_t* icon, uint8_t offsetTop, String text);
    uint8_t sdaPin_;
    uint8_t sclPin_;
    EmotionState &emotionState_;
    FanController &fanController_;
    LedBrightnessController &brightnessController_;
    SystemPowerController &systemPowerController_;
    Adafruit_SH1106 display_;
};

#endif // DISPLAY_MANAGER_HPP
