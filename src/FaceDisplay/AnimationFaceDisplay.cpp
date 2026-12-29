#include "AnimationFaceDisplay.hpp"

void AnimationFaceDisplay::playEmotion(const String &path)
{
  if (!displayReady()) return;
  const uint32_t now = millis();
  const bool changed = path != path_;
  if (!changed && now - started_ < delayMs_) return;

  started_ = now;
  delayMs_ = 1000; // Back off on missing or corrupt files.
  if (changed || !file_)
  {
    file_.close();
    path_ = path;
    if (path.isEmpty()) return;
    file_ = LittleFS.open(path, FILE_READ);
    if (!file_ || !stream_.begin(file_))
    {
      file_.close();
      return;
    }
  }
  else if (stream_.finished())
  {
    if (!file_.seek(0) || !stream_.begin(file_))
    {
      file_.close();
      return;
    }
  }

  beforeFrameRendered();
  uint32_t duration;
  const bool ok = stream_.frame(file_, duration,
      [this](uint32_t offset, uint16_t width, uint8_t count, uint16_t rgb) {
        int x = offset % width, y = offset / width;
        const Color color(rgb);
        while (count--)
        {
          drawPixel(x, y, color);
          if (++x == width)
          {
            x = 0;
            ++y;
          }
        }
      });
  if (!ok)
  {
    file_.close();
    return;
  }
  afterFrameRendered();
  delayMs_ = duration;
}
