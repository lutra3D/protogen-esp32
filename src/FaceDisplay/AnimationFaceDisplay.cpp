#include "AnimationFaceDisplay.hpp"

void AnimationFaceDisplay::playEmotion(const String &path)
{
  if (!displayReady()) return;

  const auto result = player_.update(path,
      [this](uint16_t, uint16_t) { beforeFrameRendered(); },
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
  if (result == AnimationPlayer::Result::Rendered) afterFrameRendered();
}

void AnimationFaceDisplay::showScreenFrame(const uint8_t *pixels, bool runLengthEncoded)
{
  beforeFrameRendered();
  unsigned remaining = 0;
  Color color;
  for (uint16_t y = 0; y < height_; ++y)
  {
    for (uint16_t x = 0; x < width_; ++x)
    {
      if (!remaining)
      {
        remaining = runLengthEncoded ? *pixels++ : 1;
        const uint8_t rgb = *pixels++;
        color.set((rgb >> 5) * 255 / 7, ((rgb >> 2) & 7) * 255 / 7, (rgb & 3) * 255 / 3);
      }
      drawPixel(x, y, color);
      --remaining;
    }
  }
  afterFrameRendered();
}

void AnimationFaceDisplay::endScreenStream()
{
  player_.reset();
  beforeFrameRendered();
  const Color black;
  for (uint16_t y = 0; y < height_; ++y)
    for (uint16_t x = 0; x < width_; ++x)
      drawPixel(x, y, black);
  afterFrameRendered();
}
