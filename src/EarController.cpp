#include "EarController.hpp"

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <algorithm>
#include <new>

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

  void drawStatic(const Ear &ear, uint8_t brightness)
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
      const auto &color = ear.getColorMode() == ColorMode::Animation
                              ? ear.getPicture().backupColor : ear.getColor();
      pixels_.fill(encode(color));
    }
    pixels_.show();
  }

  void beginFrame(uint16_t width, uint16_t height, uint8_t brightness)
  {
    if (!ready_) return;
    pixels_.setBrightness(brightness);
    nextSample_ = 0;
    if (width == frameWidth_ && height == frameHeight_) return;

    frameWidth_ = width;
    frameHeight_ = height;
    if (!samples_) samples_.reset(new (std::nothrow) Sample[ledsPerPanel_]);
    if (!samples_) return;

    RasterPoint min = layout_->getRasterPoint(0, ledsPerPanel_);
    RasterPoint max = min;
    for (uint16_t led = 1; led < ledsPerPanel_; ++led)
    {
      const auto point = layout_->getRasterPoint(led, ledsPerPanel_);
      min.x = std::min(min.x, point.x);
      min.y = std::min(min.y, point.y);
      max.x = std::max(max.x, point.x);
      max.y = std::max(max.y, point.y);
    }

    // One sorted sample map per output, shared by every panel in its chain.
    for (uint16_t led = 0; led < ledsPerPanel_; ++led)
    {
      const auto point = layout_->getRasterPoint(led, ledsPerPanel_);
      samples_[led] = {Picture::rasterize(point, min, max, width, height), led};
    }
    std::sort(samples_.get(), samples_.get() + ledsPerPanel_,
              [](const Sample &a, const Sample &b) { return a.pixel < b.pixel; });
  }

  void drawRun(uint32_t offset, uint8_t count, uint16_t rgb)
  {
    if (!samples_ || nextSample_ == ledsPerPanel_ || samples_[nextSample_].pixel >= offset + count)
      return;

    const uint32_t color = encode(Color(rgb));
    do
    {
      const uint16_t led = samples_[nextSample_++].led;
      for (uint16_t panel = 0; panel < totalLeds_; panel += ledsPerPanel_)
      {
        pixels_.setPixelColor(panel + led, color);
      }
    } while (nextSample_ < ledsPerPanel_ && samples_[nextSample_].pixel < offset + count);
  }

  void showFrame(const Color &backupColor)
  {
    if (!ready_) return;
    if (!samples_) pixels_.fill(encode(backupColor));
    pixels_.show();
  }

  void updateFrameBrightness(uint8_t brightness)
  {
    if (!ready_) return;
    pixels_.setBrightness(brightness);
    pixels_.show();
  }

  void blank()
  {
    if (!ready_) return;
    pixels_.clear();
    pixels_.show();
  }

  void releaseSamples()
  {
    samples_.reset();
    frameWidth_ = frameHeight_ = 0;
  }

private:
  struct Sample
  {
    uint16_t pixel;
    uint16_t led;
  };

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
  std::unique_ptr<Sample[]> samples_;
  uint16_t frameWidth_ = 0, frameHeight_ = 0;
  uint16_t nextSample_ = 0;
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
  earChanged_ = true;
}

void EarController::setGradient(Gradient gradient)
{
  const std::lock_guard<std::mutex> lock(earMutex_);
  ear_.setGradient(gradient);
  earChanged_ = true;
}

void EarController::setPicture(const Picture &picture)
{
  const std::lock_guard<std::mutex> lock(earMutex_);
  ear_.setPicture(picture);
  earChanged_ = true;
}

void EarController::applyEmotionEarGraphic(const EmotionDefinition *emotion)
{
  const std::lock_guard<std::mutex> lock(earMutex_);
  ear_ = emotion ? emotion->ear : Ear();
  earChanged_ = true;
}

void EarController::onStreamingStateChanged(StreamingState state)
{
  const bool active = state == StreamingState::Active;
  if (streaming_ == active) return;
  streaming_ = active;
  if (streaming_)
  {
    player_.reset();
    animationVisible_ = false;
    for (const auto &display : displays_)
    {
      display->releaseSamples();
      display->blank();
    }
  }
  else
  {
    const std::lock_guard<std::mutex> lock(earMutex_);
    earChanged_ = true;
  }
}

void EarController::update() {
  if (streaming_ || displays_.empty()) return;

  const uint8_t brightness = brightnessController_.getBrightness();
  const bool brightnessChanged = brightness != lastBrightness_;
  lastBrightness_ = brightness;
  bool changed;
  {
    const std::lock_guard<std::mutex> lock(earMutex_);
    changed = earChanged_;
    if (changed)
    {
      activeEar_ = ear_;
      earChanged_ = false;
    }
  }

  if (changed)
  {
    player_.reset();
    animationVisible_ = false;
    for (const auto &display : displays_) display->releaseSamples();
  }

  if (activeEar_.getColorMode() != ColorMode::Animation)
  {
    if (changed || brightnessChanged)
      for (const auto &display : displays_) display->drawStatic(activeEar_, brightness);
    return;
  }

  const auto &picture = activeEar_.getPicture();
  const auto result = player_.update(picture.path,
      [&](uint16_t width, uint16_t height) {
        for (const auto &display : displays_) display->beginFrame(width, height, brightness);
      },
      [&](uint32_t offset, uint16_t, uint8_t count, uint16_t color) {
        for (const auto &display : displays_) display->drawRun(offset, count, color);
      });

  if (result == AnimationPlayer::Result::Rendered)
  {
    for (const auto &display : displays_) display->showFrame(picture.backupColor);
    animationVisible_ = true;
  }
  else if (result == AnimationPlayer::Result::Unavailable)
  {
    // Discard any partial frame and show the saved color while retrying.
    for (const auto &display : displays_) display->drawStatic(activeEar_, brightness);
    animationVisible_ = false;
  }
  else if (brightnessChanged)
  {
    for (const auto &display : displays_)
    {
      if (animationVisible_) display->updateFrameBrightness(brightness);
      else display->drawStatic(activeEar_, brightness);
    }
  }
}
