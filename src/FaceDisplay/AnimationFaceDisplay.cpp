#include "AnimationFaceDisplay.hpp"
#include "ScreenPacket.hpp"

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
  int x = 0, y = 0;
  ScreenPacket::decodeFrame(pixels, size_t(width_) * height_, runLengthEncoded,
      [&](uint16_t rgb, uint8_t count) {
        const Color color((rgb >> 8) * 17, ((rgb >> 4) & 15) * 17, (rgb & 15) * 17);
        while (count--)
        {
          drawPixel(x, y, color);
          if (++x == width_)
          {
            x = 0;
            ++y;
          }
        }
      });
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
