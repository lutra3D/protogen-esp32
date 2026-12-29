#include "EarController.hpp"

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <algorithm>
#include <new>

namespace
{
constexpr uint32_t earRefreshIntervalMs = 250;
constexpr uint32_t pictureRetryDelayMs = 1000;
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

  bool preparePicture(const Picture &picture)
  {
    if (!ready_)
    {
      return true;
    }
    if (!samples_)
    {
      samples_.reset(new (std::nothrow) PictureSample[ledsPerPanel_]);
      if (!samples_)
      {
        return false;
      }
    }

    for (uint16_t index = 0; index < ledsPerPanel_; ++index)
    {
      const auto point = layout_->getRasterPoint(index, ledsPerPanel_);
      samples_[index] = {picture.rasterize(point, min_, max_), index, 0};
    }
    // Sort by source position so each decoded row only visits its own samples.
    std::sort(samples_.get(), samples_.get() + ledsPerPanel_, [](const PictureSample &a, const PictureSample &b) {
      return a.source < b.source;
    });
    return true;
  }

  void clearPicture()
  {
    if (samples_)
    {
      for (uint16_t index = 0; index < ledsPerPanel_; ++index)
      {
        samples_[index].color = 0;
      }
    }
  }

  void readPictureLine(const GifPlayer::Scanline &line, uint16_t width)
  {
    if (!samples_)
    {
      return;
    }

    const uint32_t start = static_cast<uint32_t>(line.y()) * width + line.x();
    const auto end = samples_.get() + ledsPerPanel_;
    auto sample = std::lower_bound(samples_.get(), end, start, [](const PictureSample &entry, uint32_t source) {
      return entry.source < source;
    });
    for (; sample != end && sample->source < start + line.width(); ++sample)
    {
      line.readPixel(sample->source - start, sample->color);
    }
  }

  void releasePicture()
  {
    samples_.reset();
  }

  void update(const Ear &ear, uint8_t brightness, bool pictureReady)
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
    else if (pictureReady && samples_)
    {
      for (uint16_t index = 0; index < ledsPerPanel_; ++index)
      {
        const auto &sample = samples_[index];
        const uint32_t color = encode(Color(sample.color));
        for (uint16_t offset = 0; offset < totalLeds_; offset += ledsPerPanel_)
        {
          pixels_.setPixelColor(offset + sample.led, color);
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
  struct PictureSample
  {
    uint32_t source;
    uint16_t led;
    uint16_t color;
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
  RasterPoint min_;
  RasterPoint max_;
  std::unique_ptr<PictureSample[]> samples_;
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
    activePicture_.path = picture.path;
    pictureReady_ = false;
    pictureRetryAt_ = now;
  }

  if (!picturePlayer_)
  {
    if (picture.path.isEmpty() || static_cast<int32_t>(now - pictureRetryAt_) < 0)
    {
      return false;
    }
    picturePlayer_.reset(new (std::nothrow) GifPlayer);
    if (!picturePlayer_)
    {
      Serial.println(F("[E] Insufficient memory for the ear GIF decoder"));
      pictureRetryAt_ = now + pictureRetryDelayMs;
      return false;
    }
  }
  if (!picturePlayer_->open(picture.path))
  {
    releasePicturePlayback();
    pictureRetryAt_ = now + pictureRetryDelayMs;
    return false;
  }

  const auto width = picturePlayer_->getWidth();
  const auto height = picturePlayer_->getHeight();
  if (width != activePicture_.width || height != activePicture_.height)
  {
    activePicture_.width = width;
    activePicture_.height = height;
    for (const auto &display : displays_)
    {
      if (!display->preparePicture(activePicture_))
      {
        Serial.printf("[E] Insufficient memory for the ear GIF samples: %s\n", picture.path.c_str());
        releasePicturePlayback();
        pictureRetryAt_ = now + pictureRetryDelayMs;
        return false;
      }
    }
  }

  const bool frameReady = picturePlayer_->playScanlines(
      [this](bool firstFrame) {
        if (firstFrame)
        {
          for (const auto &display : displays_)
          {
            display->clearPicture();
          }
        }
      },
      [this, width](const GifPlayer::Scanline &line) {
        for (const auto &display : displays_)
        {
          display->readPictureLine(line, width);
        }
      });
  if (!picturePlayer_->isOpen())
  {
    releasePicturePlayback();
    pictureRetryAt_ = now + pictureRetryDelayMs;
    return true;
  }
  pictureReady_ = pictureReady_ || frameReady;
  return frameReady;
}

void EarController::releasePicturePlayback()
{
  for (const auto &display : displays_)
  {
    display->releasePicture();
  }
  picturePlayer_.reset();
  activePicture_.width = 0;
  activePicture_.height = 0;
  pictureReady_ = false;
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
    releasePicturePlayback();
    activePicture_.path = "";
  }

  if (changed)
  {
    lastBrightness_ = brightness;
    for (const auto &display : displays_)
    {
      display->update(activeEar_, brightness, pictureReady_);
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
