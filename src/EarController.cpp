#include "EarController.hpp"

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <algorithm>
#include <new>

namespace
{
constexpr uint32_t earRefreshIntervalMs = 250;
}

class EarController::DisplayOutput
{
public:
  DisplayOutput(std::unique_ptr<const RasterDisplay> layout, uint8_t pin, uint16_t chainLength, const char *name)
      : layout_(std::move(layout)),
        ledsPerPanel_(layout_->getLedCount()),
        totalLeds_(ledsPerPanel_ * chainLength),
        pixels_(totalLeds_, pin, NEO_GRB + NEO_KHZ800),
        name_(name)
  {
    min_ = max_ = layout_->getRasterPoint(0, ledsPerPanel_);
    for (uint16_t index = 1; index < ledsPerPanel_; ++index)
    {
      const auto point = layout_->getRasterPoint(index, ledsPerPanel_);
      min_.x = std::min(min_.x, point.x);
      min_.y = std::min(min_.y, point.y);
      max_.x = std::max(max_.x, point.x);
      max_.y = std::max(max_.y, point.y);
    }
  }

  bool begin(uint8_t brightness)
  {
    ready_ = pixels_.numPixels() == totalLeds_ && pixels_.begin();
    if (!ready_)
    {
      Serial.printf("[E] Could not initialize NeoPixel display %s on GPIO %d\n", name_, pixels_.getPin());
      return false;
    }

    pixels_.setBrightness(brightness);
    pixels_.clear();
    pixels_.show();
    Serial.printf("[I] %s: %u NeoPixels on GPIO %d\n", name_, static_cast<unsigned>(totalLeds_), pixels_.getPin());
    return true;
  }

  void show()
  {
    if (ready_)
    {
      pixels_.show();
    }
  }

  void update(const Ear &ear, uint8_t brightness, const Picture &picture, const uint16_t *frame)
  {
    if (!ready_)
    {
      return;
    }

    pixels_.setBrightness(brightness);
    if (ear.getGraphicMode() == EarGraphicMode::Gradient)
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
    else if (frame != nullptr)
    {
      for (uint16_t index = 0; index < ledsPerPanel_; ++index)
      {
        const auto point = layout_->getRasterPoint(index, ledsPerPanel_);
        const uint32_t color = encode(picture.rasterize(point, min_, max_, frame));
        for (uint16_t offset = 0; offset < totalLeds_; offset += ledsPerPanel_)
        {
          pixels_.setPixelColor(offset + index, color);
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
  RasterPoint min_;
  RasterPoint max_;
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

Ear EarController::getEar()
{
  const std::lock_guard<std::mutex> lock(earMutex_);
  return ear_;
}

bool EarController::updatePicture(const Picture &picture)
{
  const uint32_t now = millis();
  if (picture.path != activePicture_.path)
  {
    picturePixels_.reset();
    activePicture_ = picture;
    pictureAllocationAt_ = now;
  }

  if (!picturePlayer_ && static_cast<int32_t>(now - pictureAllocationAt_) >= 0)
  {
    picturePlayer_.reset(new (std::nothrow) GifPlayer);
    if (!picturePlayer_)
    {
      Serial.println(F("[E] Insufficient memory for the ear GIF decoder"));
      pictureAllocationAt_ = now + 1000;
    }
  }
  if (!picturePlayer_ || !picturePlayer_->open(picture.path))
  {
    const bool hadFrame = static_cast<bool>(picturePixels_);
    picturePixels_.reset();
    return hadFrame;
  }

  const auto width = picturePlayer_->getWidth();
  const auto height = picturePlayer_->getHeight();
  const size_t pixelCount = static_cast<size_t>(width) * height;
  if (width != activePicture_.width || height != activePicture_.height)
  {
    picturePixels_.reset();
    activePicture_.width = width;
    activePicture_.height = height;
    pictureAllocationAt_ = now;
  }
  if (!picturePixels_)
  {
    if (pixelCount == 0 || static_cast<int32_t>(now - pictureAllocationAt_) < 0)
    {
      return false;
    }
    picturePixels_.reset(new (std::nothrow) uint16_t[pixelCount]());
    if (!picturePixels_)
    {
      Serial.printf("[E] Insufficient memory for ear GIF %s\n", picture.path.c_str());
      pictureAllocationAt_ = now + 1000;
      return false;
    }
  }

  const bool frameReady = picturePlayer_->playFrame(
      [this, pixelCount](bool firstFrame) {
        if (firstFrame)
        {
          std::fill_n(picturePixels_.get(), pixelCount, 0);
        }
      },
      [this, width, height](int x, int y, uint16_t color) {
        if (x >= 0 && x < width && y >= 0 && y < height)
        {
          picturePixels_[static_cast<size_t>(y) * width + x] = color;
        }
      });
  if (!picturePlayer_->isOpen())
  {
    picturePixels_.reset();
    return true;
  }
  return frameReady;
}

void EarController::update()
{
  if (displays_.empty())
  {
    return;
  }

  const uint8_t brightness = brightnessController_.getBrightness();
  bool changed = brightness != lastBrightness_;
  {
    const std::lock_guard<std::mutex> lock(earMutex_);
    if (earChanged_)
    {
      activeEar_ = ear_;
      earChanged_ = false;
      changed = true;
    }
  }

  if (activeEar_.getGraphicMode() == EarGraphicMode::Picture)
  {
    changed = updatePicture(activeEar_.getPicture()) || changed;
  }
  else if (picturePlayer_ || !activePicture_.path.isEmpty())
  {
    picturePlayer_.reset();
    picturePixels_.reset();
    activePicture_ = Picture();
  }

  if (changed)
  {
    lastBrightness_ = brightness;
    for (const auto &display : displays_)
    {
      display->update(activeEar_, brightness, activePicture_, picturePixels_.get());
    }
  }
  else if (millis() - lastShowAt_ >= earRefreshIntervalMs)
  {
    // Resend an unchanged frame so it can recover from a missed transmission.
    for (const auto &display : displays_)
    {
      display->show();
    }
  }
  else
  {
    return;
  }
  lastShowAt_ = millis();
}

void EarController::applyEmotionEarGraphic(const EmotionDefinition *emotion)
{
  if (emotion == nullptr)
  {
    return;
  }

  const std::lock_guard<std::mutex> lock(earMutex_);
  ear_ = emotion->ear;
  earChanged_ = true;
}
