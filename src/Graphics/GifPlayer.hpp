#ifndef GIF_PLAYER_HPP
#define GIF_PLAYER_HPP

#include <AnimatedGIF.h>
#include <Arduino.h>
#include <functional>

class GifPlayer
{
public:
  class Scanline
  {
  public:
    int x() const { return line_.iX; }
    int y() const { return line_.iY + line_.y; }
    int width() const { return line_.iWidth; }
    // Transparent pixels leave the destination unchanged.
    bool readPixel(int column, uint16_t &rgb565) const;

  private:
    friend class GifPlayer;
    explicit Scanline(const GIFDRAW &line) : line_(line) {}
    const GIFDRAW &line_;
  };

  using BeforeFrame = std::function<void(bool firstFrame)>;
  using DrawPixel = std::function<void(int x, int y, uint16_t rgb565)>;
  using DrawScanline = std::function<void(const Scanline &line)>;

  GifPlayer() = default;
  ~GifPlayer();
  GifPlayer(const GifPlayer &) = delete;
  GifPlayer &operator=(const GifPlayer &) = delete;

  bool open(const String &path);
  void stop();
  bool isOpen() const { return opened_; }
  uint16_t getWidth();
  uint16_t getHeight();
  bool playFrame(const BeforeFrame &beforeFrame, const DrawPixel &drawPixel);
  bool playScanlines(const BeforeFrame &beforeFrame, const DrawScanline &drawScanline);

private:
  static void *fileOpen(const char *path, int32_t *size);
  static void fileClose(void *handle);
  static int32_t fileRead(GIFFILE *handle, uint8_t *buffer, int32_t length);
  static int32_t fileSeek(GIFFILE *handle, int32_t position);
  static void drawLine(GIFDRAW *line);

  AnimatedGIF gif_;
  String path_;
  uint32_t nextFrameAt_ = 0;
  uint32_t nextOpenAt_ = 0;
  bool opened_ = false;
  bool firstFrame_ = true;
};

#endif
