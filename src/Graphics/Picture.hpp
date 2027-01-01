#pragma once

#include <ArduinoJson.h>
#include "Color.hpp"
#include "RasterDisplay.hpp"

struct Picture
{
  String path;
  uint16_t width = 0;
  uint16_t height = 0;
  Color backupColor{0, 0, 0};

  bool readMetadata();
  void serialize(JsonVariant json) const;
  bool deserialize(JsonObjectConst json, String &error);

  // Return the row-major pixel sampled by an LED in the panel's bounds.
  static uint16_t rasterize(RasterPoint point, RasterPoint min, RasterPoint max,
                            uint16_t frameWidth, uint16_t frameHeight);
};
