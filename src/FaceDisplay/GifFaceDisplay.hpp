#ifndef FACE_DISPLAY_HPP
#define FACE_DISPLAY_HPP

#include "Graphics/Color.hpp"
#include "Graphics/GifPlayer.hpp"

class GifFaceDisplay {
public:
  virtual ~GifFaceDisplay() = default;
  virtual bool begin() = 0;
  virtual bool displayReady() const = 0;

  void playEmotion(const String &emotionPath);

protected:
  virtual void drawPixel(int x, int y, Color color) = 0;
  virtual void afterFrameRendered();
  virtual void beforeFrameRendered();

private:
  GifPlayer player_;
};

#endif // FACE_DISPLAY_HPP
