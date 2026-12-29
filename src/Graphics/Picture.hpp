#ifndef PICTURE_HPP
#define PICTURE_HPP

#include <ArduinoJson.h>

#include "Color.hpp"
#include "RasterDisplay.hpp"

struct Picture
{
  String path;
  uint16_t width = 0;
  uint16_t height = 0;

  bool readGifMetadata(String &error);
  Color rasterize(RasterPoint point, RasterPoint min, RasterPoint max, const uint16_t *pixels) const;
  void serialize(JsonVariant json) const;
  bool deserialize(JsonObjectConst object, String &error);
};

#endif
