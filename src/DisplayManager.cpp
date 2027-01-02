#include "DisplayManager.hpp"

#include <WiFi.h>
#include <Wire.h>

namespace {
constexpr uint8_t kDisplayAddress = 0x3C;
constexpr uint8_t kRotation = 2;

String FormatHex(uint8_t value) {
  String text = String(value, HEX);
  if (text.length() < 2) {
    text = "0" + text;
  }
  text.toUpperCase();
  return text;
}

const uint8_t FAN_ICON_12X12[] PROGMEM = {
  0x7f, 0xe0, 0xa1, 0x50, 0xe3, 0x30, 0xb6, 0x10, 
  0x9f, 0x70, 0x8f, 0xd0, 0xbf, 0x10, 0xaf, 0x90, 
	0xe6, 0xd0, 0xcc, 0x70, 0xa8, 0x50, 0x7f, 0xe0
};

const uint8_t WIFI_ICON_12X12[] PROGMEM = {
  0x00, 0x00, 0x06, 0x00, 0x1f, 0x80, 0x20, 0x40,
  0x4f, 0x20, 0x10, 0x80, 0x26, 0x40, 0x09, 0x00, 
  0x06, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00
};

const uint8_t BRIGHTNESS_ICON_12X12[] PROGMEM = {
  0x03, 0x00, 0x04, 0x00, 0xc0, 0x00, 0xe1, 0x00,
  0x77, 0x00, 0x30, 0x00, 0x30, 0x00, 0x77, 0x00, 
	0xe0, 0x00, 0xc0, 0x00, 0x06, 0x00, 0x03, 0x00
};

const unsigned char POWER_ICON_12X12 [] PROGMEM = {
	0x00, 0x00, 0x00, 0x40, 0x01, 0xc0, 0x03, 0x80, 
  0x07, 0x00, 0x06, 0x00, 0x07, 0x00, 0x03, 0x80, 
	0x07, 0x00, 0x0e, 0x00, 0x18, 0x00, 0x00, 0x00
};
} // namespace

DisplayManager::DisplayManager(uint8_t sdaPin, uint8_t sclPin,
                               EmotionState &emotionState,
                               FanController &fanController,
                               LedBrightnessController &brightnessController,
                               SystemPowerController &systemPowerController)
    : sdaPin_(sdaPin),
      sclPin_(sclPin),
      emotionState_(emotionState),
      fanController_(fanController),
      brightnessController_(brightnessController),
      systemPowerController_(systemPowerController),
      display_() {}

void DisplayManager::begin() {
  Wire.begin(sdaPin_, sclPin_);
  display_.begin(SH1106_EXTERNALVCC, kDisplayAddress);

  display_.clearDisplay();
  display_.setTextSize(1);
  display_.setTextColor(WHITE);
  display_.setRotation(kRotation);
  display_.display();
}

void DisplayManager::onStreamingStateChanged(StreamingState state)
{
  const bool active = state == StreamingState::Active;
  if (streaming_ == active) return;
  streaming_ = active;
  if (!streaming_) return;

  const auto *message = F("Streaming...");
  int16_t x, y;
  uint16_t width, height;
  display_.clearDisplay();
  display_.setTextSize(1);
  display_.getTextBounds(message, 0, 0, &x, &y, &width, &height);
  display_.setCursor((display_.width() - int(width)) / 2 - x,
                     (display_.height() - int(height)) / 2 - y);
  display_.print(message);
  display_.display();
}

void DisplayManager::update() {
  if (streaming_) return;
  renderStatus();
  display_.display();
}

void DisplayManager::renderStatus() {
  const uint8_t lineHeight = 14;
  const uint8_t firstLineHeight = 18;
  
  display_.clearDisplay();
  display_.setCursor(0, 0);

  display_.setTextSize(2);
  display_.println(emotionState_.getDisplayEmotion());
  
  display_.setTextSize(1);
  DrawIconLine(FAN_ICON_12X12, firstLineHeight, formatFanInfo());
  DrawIconLine(BRIGHTNESS_ICON_12X12, firstLineHeight+lineHeight, formatEarInfo());

  uint8_t statusLine = 2;
  if (systemPowerController_.isEnabled()) {
    DrawIconLine(POWER_ICON_12X12, firstLineHeight + statusLine * lineHeight, formatSystemPowerInfo());
  }
  else {     
    IPAddress ip = WiFi.softAPIP();
    DrawIconLine(WIFI_ICON_12X12, firstLineHeight + statusLine * lineHeight, ip.toString());
  }
}

void DisplayManager::DrawIconLine(const uint8_t* icon, uint8_t offsetTop, String text){
  const uint8_t lineOffsetPx = 2;
  const uint8_t iconSize = 12;
  const uint8_t textOffsetLeft = 20;

  display_.drawBitmap(0,offsetTop, icon, iconSize, iconSize, WHITE);
  display_.setCursor(textOffsetLeft,offsetTop+lineOffsetPx);
  display_.print(text);
}

String DisplayManager::formatEarInfo() const {
  String line = F("");
  line += String(static_cast<int>(brightnessController_.getBrightnessPercent() + 0.5f));
  line += F("%");
  return line;
}

String DisplayManager::formatFanInfo() const {
  String line = F("");
  line += String(static_cast<int>(fanController_.getDutyCyclePercent()));
  line += F("%");
  return line;
}

String DisplayManager::formatSystemPowerInfo() {
  return systemPowerController_.readPowerInfo();
}
