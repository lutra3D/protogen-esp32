#include "Picture.hpp"

#include <AnimatedGIF.h>
#include <LittleFS.h>
#include <algorithm>
#include <cmath>
#include <cstring>

bool Picture::readGifMetadata(String &error)
{
  File file = LittleFS.open(path, FILE_READ);
  uint8_t header[13];
  if (!file || file.isDirectory() || file.read(header, sizeof(header)) != sizeof(header) ||
      (memcmp(header, "GIF87a", 6) != 0 && memcmp(header, "GIF89a", 6) != 0))
  {
    error = F("Ear picture must reference an existing GIF file.");
    return false;
  }

  const uint16_t gifWidth = header[6] | (header[7] << 8);
  const uint16_t gifHeight = header[8] | (header[9] << 8);
  if (gifWidth == 0 || gifWidth > MAX_WIDTH || gifHeight == 0 || gifHeight > INT16_MAX)
  {
    error = F("Ear picture has unsupported GIF dimensions.");
    return false;
  }

  width = gifWidth;
  height = gifHeight;
  return true;
}

Color Picture::rasterize(RasterPoint point, RasterPoint min, RasterPoint max,
                         const uint16_t *pixels) const
{
  if (pixels == nullptr || width == 0 || height == 0)
  {
    return Color(0, 0, 0);
  }

  // Fit the GIF inside the panel, preserving aspect ratio and sampling at LED centers.
  const float scale = std::min((max.x - min.x + 1.0f) / width, (max.y - min.y + 1.0f) / height);
  const float centerX = (min.x + max.x) / 2.0f;
  const float centerY = (min.y + max.y) / 2.0f;
  const int x = static_cast<int>(floorf((point.x - centerX) / scale + width / 2.0f));
  const int y = static_cast<int>(floorf((point.y - centerY) / scale + height / 2.0f));
  if (x < 0 || x >= width || y < 0 || y >= height)
  {
    return Color(0, 0, 0);
  }

  return Color(pixels[static_cast<size_t>(y) * width + x]);
}

void Picture::serialize(JsonVariant json) const
{
  json["path"] = path;
  if (width && height)
  {
    json["width"] = width;
    json["height"] = height;
  }
}

bool Picture::deserialize(JsonObjectConst object, String &error)
{
  const String filePath = object["path"].as<String>();
  if (!object["path"].is<String>() || !filePath.startsWith("/") || filePath.length() < 2)
  {
    error = F("Ear picture 'path' must be an absolute LittleFS path.");
    return false;
  }

  const auto jsonWidth = object["width"];
  const auto jsonHeight = object["height"];
  if ((!jsonWidth.isNull() || !jsonHeight.isNull()) &&
      (!jsonWidth.is<uint16_t>() || !jsonHeight.is<uint16_t>() ||
       jsonWidth.as<uint16_t>() == 0 || jsonHeight.as<uint16_t>() == 0))
  {
    error = F("Ear picture 'width' and 'height' must be positive integers.");
    return false;
  }

  path = filePath;
  width = jsonWidth.as<uint16_t>();
  height = jsonHeight.as<uint16_t>();
  return true;
}
