#include "GifPlayer.hpp"

#include <LittleFS.h>
#include <algorithm>
#include <cstring>
#include <new>

namespace
{
constexpr uint32_t retryDelayMs = 1000;

struct GifFile
{
  File file;
  int32_t paletteReadLength;
};
}

GifPlayer::~GifPlayer()
{
  stop();
}

bool GifPlayer::open(const String &path)
{
  const uint32_t now = millis();
  if (path != path_)
  {
    stop();
    path_ = path;
    nextOpenAt_ = now;
  }
  if (opened_)
  {
    return true;
  }
  if (path_.isEmpty() || static_cast<int32_t>(now - nextOpenAt_) < 0)
  {
    return false;
  }

  gif_.begin(LITTLE_ENDIAN_PIXELS);
  if (!gif_.open(path_.c_str(), fileOpen, fileClose, fileRead, fileSeek, drawLine) ||
      gif_.getCanvasWidth() <= 0 || gif_.getCanvasHeight() <= 0)
  {
    gif_.close();
    nextOpenAt_ = now + retryDelayMs;
    Serial.printf("[E] Failed to open GIF %s\n", path_.c_str());
    return false;
  }

  opened_ = true;
  firstFrame_ = true;
  nextFrameAt_ = now;
  return true;
}

void GifPlayer::stop()
{
  if (opened_)
  {
    gif_.close();
    opened_ = false;
  }
  path_ = "";
}

uint16_t GifPlayer::getWidth()
{
  return opened_ ? gif_.getCanvasWidth() : 0;
}

uint16_t GifPlayer::getHeight()
{
  return opened_ ? gif_.getCanvasHeight() : 0;
}

bool GifPlayer::playFrame(const BeforeFrame &beforeFrame, const DrawPixel &drawPixel)
{
  return playScanlines(beforeFrame, [&drawPixel](const Scanline &line) {
    for (int column = 0; column < line.width(); ++column)
    {
      uint16_t color;
      if (line.readPixel(column, color))
      {
        drawPixel(line.x() + column, line.y(), color);
      }
    }
  });
}

bool GifPlayer::playScanlines(const BeforeFrame &beforeFrame, const DrawScanline &drawScanline)
{
  const uint32_t now = millis();
  if (!opened_ || static_cast<int32_t>(now - nextFrameAt_) < 0)
  {
    return false;
  }

  beforeFrame(firstFrame_);
  int durationMs = 0;
  // AnimatedGIF passes this context back synchronously for each decoded scanline.
  const DrawScanline *callback = &drawScanline;
  const int result = gif_.playFrame(false, &durationMs, &callback);
  const int error = gif_.getLastError();
  if (result < 0 || (firstFrame_ && error == GIF_EMPTY_FRAME))
  {
    Serial.printf("[E] GIF play error %d: %s\n", error, path_.c_str());
    gif_.close();
    opened_ = false;
    nextOpenAt_ = now + retryDelayMs;
    return false;
  }

  firstFrame_ = result == 0;
  if (firstFrame_)
  {
    gif_.reset();
  }
  nextFrameAt_ = now + std::max(durationMs, 1);
  return error != GIF_EMPTY_FRAME;
}

void *GifPlayer::fileOpen(const char *path, int32_t *size)
{
  File file = LittleFS.open(path, FILE_READ);
  if (!file || file.isDirectory() || file.size() < 13 || file.size() > INT32_MAX)
  {
    return nullptr;
  }

  *size = file.size();
  return new (std::nothrow) GifFile{std::move(file), 0};
}

void GifPlayer::fileClose(void *handle)
{
  delete static_cast<GifFile *>(handle);
}

int32_t GifPlayer::fileRead(GIFFILE *handle, uint8_t *buffer, int32_t length)
{
  auto &source = *static_cast<GifFile *>(handle->fHandle);
  const int32_t start = handle->iPos;
  const int32_t bytesToRead = std::min(length, handle->iSize - handle->iPos);
  if (length <= 0 || bytesToRead < 0)
  {
    return 0;
  }

  const int32_t bytesRead = bytesToRead == 0 ? 0 : source.file.read(buffer, bytesToRead);
  handle->iPos = source.file.position();
  const int32_t paletteReadLength = source.paletteReadLength;
  source.paletteReadLength = 0;
  if (start == 0 && bytesRead >= 13 && (buffer[10] & 0x80))
  {
    const int32_t paletteSize = 3 * (2 << (buffer[10] & 7));
    if (handle->iSize >= 13 + paletteSize)
    {
      source.paletteReadLength = paletteSize;
    }
  }
  // AnimatedGIF requests a full palette after the first read, even when that
  // read already included it. Pad the redundant read for short GIF files.
  if (length == paletteReadLength && bytesRead == bytesToRead && bytesRead < length)
  {
    std::memset(buffer + bytesRead, 0, length - bytesRead);
    return length;
  }
  return bytesRead;
}

int32_t GifPlayer::fileSeek(GIFFILE *handle, int32_t position)
{
  auto &source = *static_cast<GifFile *>(handle->fHandle);
  source.paletteReadLength = 0;
  if (!source.file.seek(std::max<int32_t>(0, std::min(position, handle->iSize)), SeekSet))
  {
    return -1;
  }

  handle->iPos = source.file.position();
  return handle->iPos;
}

void GifPlayer::drawLine(GIFDRAW *line)
{
  const auto &drawScanline = **static_cast<const DrawScanline **>(line->pUser);
  drawScanline(Scanline(*line));
}

bool GifPlayer::Scanline::readPixel(int column, uint16_t &rgb565) const
{
  uint8_t index = line_.pPixels[column];
  if (line_.ucHasTransparency && index == line_.ucTransparent)
  {
    if (line_.ucDisposalMethod != 2)
    {
      return false;
    }
    index = line_.ucBackground;
  }
  rgb565 = line_.pPalette[index];
  return true;
}
