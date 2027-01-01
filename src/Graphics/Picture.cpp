#include "Picture.hpp"

#include <LittleFS.h>
#include <cmath>
#include "AnimationStream.hpp"

namespace
{
bool isAnimationPath(const String &path)
{
  return path.startsWith("/anims/") && path.indexOf("/../") < 0 && path.indexOf('\\') < 0 &&
         path.substring(path.length() - 5).equalsIgnoreCase(".anim");
}

uint16_t sample(float position, float min, float max, uint16_t extent)
{
  const float unit = max > min ? (position - min) / (max - min) : 0.5f;
  return static_cast<uint16_t>(lroundf(unit * (extent - 1)));
}
}

uint16_t Picture::rasterize(RasterPoint point, RasterPoint min, RasterPoint max,
                            uint16_t frameWidth, uint16_t frameHeight)
{
  const uint16_t x = sample(point.x, min.x, max.x, frameWidth);
  const uint16_t y = sample(point.y, min.y, max.y, frameHeight);
  return uint32_t(y) * frameWidth + x;
}

bool Picture::readMetadata()
{
  if (!isAnimationPath(path)) return false;

  File file = LittleFS.open(path, FILE_READ);
  AnimationStream stream;
  if (!file || !stream.begin(file)) return false;

  uint32_t duration, red = 0, green = 0, blue = 0, litPixels = 0;
  const bool valid = stream.frame(file, duration,
      [&](uint32_t, uint16_t, uint8_t count, uint16_t rgb) {
        if (rgb == 0) return; // Ignore the unlit background.
        const Color color(rgb);
        red += count * color.getRed();
        green += count * color.getGreen();
        blue += count * color.getBlue();
        litPixels += count;
      });
  if (!valid) return false;

  width = stream.width();
  height = stream.height();
  if (litPixels == 0) backupColor.set(0, 0, 0);
  else backupColor.set(red / litPixels, green / litPixels, blue / litPixels);
  return true;
}

void Picture::serialize(JsonVariant json) const
{
  json["path"] = path;
  json["width"] = width;
  json["height"] = height;
  json["backupColor"] = backupColor.toHexString();
}

bool Picture::deserialize(JsonObjectConst json, String &error)
{
  const String filePath = json["path"].as<String>();
  if (!isAnimationPath(filePath))
  {
    error = F("Choose an ear animation path under /anims/ ending in .anim.");
    return false;
  }

  const auto savedWidth = json["width"];
  const auto savedHeight = json["height"];
  if ((!savedWidth.isNull() && (!savedWidth.is<uint16_t>() || savedWidth.as<uint16_t>() > AnimationStream::maxWidth)) ||
      (!savedHeight.isNull() && (!savedHeight.is<uint16_t>() || savedHeight.as<uint16_t>() > AnimationStream::maxHeight)))
  {
    error = F("Invalid ear animation dimensions.");
    return false;
  }

  Color savedColor(0, 0, 0);
  if (!json["backupColor"].isNull() && !savedColor.setFromHex(json["backupColor"].as<String>()))
  {
    error = F("Invalid ear animation backup color.");
    return false;
  }

  path = filePath;
  width = savedWidth.as<uint16_t>();
  height = savedHeight.as<uint16_t>();
  backupColor = savedColor;
  return true;
}
