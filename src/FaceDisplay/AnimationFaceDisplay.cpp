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
