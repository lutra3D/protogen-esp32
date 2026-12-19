#include "EarController.hpp"

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

class EarController::DisplayOutput
{
public:
  DisplayOutput(std::unique_ptr<const RasterDisplay> layout, uint8_t pin, uint16_t chainLength, const char *name)
      : layout_(std::move(layout)),
        ledsPerPanel_(layout_->getLedCount()),
        totalLeds_(ledsPerPanel_ * chainLength),
        pixels_(totalLeds_, pin, NEO_GRB + NEO_KHZ800),
        name_(name) {}

  bool begin(uint8_t brightness)
  {
    ready_ = pixels_.numPixels() == totalLeds_ && pixels_.begin();
    if (!ready_)
    {
      Serial.printf("[E] Could not initialize NeoPixel display %s on GPIO %d\n", name_, pixels_.getPin());
      return false;
    }

    pixels_.setBrightness(brightness);
    return true;
  }

  void update(const Ear &ear, uint8_t brightness)
  {
    if (!ready_)
    {
      return;
    }

    pixels_.setBrightness(brightness);
    if (ear.getColorMode() == ColorMode::Gradient)
    {
      const auto &gradient = ear.getGradient();
      for (uint16_t offset = 0; offset < totalLeds_; offset += ledsPerPanel_)
      {
        for (uint16_t index = 0; index < ledsPerPanel_; ++index)
        {
          const Color color = gradient.rasterize(index, ledsPerPanel_, *layout_);
          pixels_.setPixelColor(offset + index, encode(color));
        }
      }
    }
    else
    {
      pixels_.fill(encode(ear.getColor()));
    }
    pixels_.show();
  }

private:
  static uint32_t encode(const Color &color)
  {
    return Adafruit_NeoPixel::gamma32(Adafruit_NeoPixel::Color(color.getRed(), color.getGreen(), color.getBlue()));
  }

  std::unique_ptr<const RasterDisplay> layout_;
  const uint16_t ledsPerPanel_;
  const uint16_t totalLeds_;
  Adafruit_NeoPixel pixels_;
  const char *name_;
  bool ready_ = false;
};

EarController::EarController(LedBrightnessController &brightnessController)
    : brightnessController_(brightnessController) {}

EarController::~EarController() = default;

bool EarController::addDisplay(std::unique_ptr<const RasterDisplay> display, uint8_t dataPin,
                               uint16_t chainLength, const char *name)
{
  if (!display || display->getLedCount() == 0 || chainLength == 0 ||
      chainLength > maxLedsPerOutput / display->getLedCount())
  {
    return false;
  }

  std::unique_ptr<DisplayOutput> output(new DisplayOutput(std::move(display), dataPin, chainLength, name));
  displays_.push_back(std::move(output));
  return true;
}

bool EarController::begin() {
  const uint8_t brightness = brightnessController_.getBrightness();
  bool allReady = true;
  for (const auto &display : displays_)
  {
    if (!display->begin(brightness))
    {
      allReady = false;
    }
  }
  return allReady;
}

void EarController::setColor(Color color)
{
  const std::lock_guard<std::mutex> lock(earMutex_);
  ear_.setColor(color);
}

void EarController::setGradient(Gradient gradient)
{
  const std::lock_guard<std::mutex> lock(earMutex_);
  ear_.setGradient(gradient);
}

Ear &EarController::getEar() { return ear_; }

void EarController::update() {
  const uint8_t brightness = brightnessController_.getBrightness();
  Ear ear;
  {
    const std::lock_guard<std::mutex> lock(earMutex_);
    ear = ear_;
  }

  for (const auto &display : displays_)
  {
    display->update(ear, brightness);
  }
}

void EarController::applyEmotionEarColor(const EmotionDefinition *emotion)
{
  if (emotion == nullptr)
  {
    return;
  }

  if (emotion->earColorMode == ColorMode::Gradient)
  {
    Serial.println(F("[D] Setting ear gradient"));
    setGradient(emotion->earGradient);
    return;
  }

  Serial.println(F("[D] Setting ear color"));
  setColor(emotion->earColor);
}
