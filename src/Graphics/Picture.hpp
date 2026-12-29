#ifndef PICTURE_HPP
#define PICTURE_HPP

#include <Arduino.h>
#include <ArduinoJson.h>

#include "RasterDisplay.hpp"

struct Picture
{
  static constexpr uint32_t outsideImage = UINT32_MAX;

  String path;
  uint16_t width = 0;
  uint16_t height = 0;

  bool readGifMetadata(String &error);
  uint32_t rasterize(RasterPoint point, RasterPoint min, RasterPoint max) const;
  void serialize(JsonVariant json) const;
  bool deserialize(JsonObjectConst object, String &error);
};

#endif
