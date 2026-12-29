#include "GifFaceDisplay.hpp"

void GifFaceDisplay::playEmotion(const String &emotionPath)
{
  if (!displayReady() || !player_.open(emotionPath))
  {
    return;
  }

  if (player_.playFrame(
          [this](bool) { beforeFrameRendered(); },
          [this](int x, int y, uint16_t color) { drawPixel(x, y, Color(color)); }))
  {
    afterFrameRendered();
  }
}

void GifFaceDisplay::afterFrameRendered()
{
}

void GifFaceDisplay::beforeFrameRendered()
{
}
