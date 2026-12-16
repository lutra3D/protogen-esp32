#ifndef RASTER_DISPLAY_HPP
#define RASTER_DISPLAY_HPP

#include <stdint.h>

struct RasterPoint
{
  float x;
  float y;
};

class RasterDisplay
{
public:
  virtual ~RasterDisplay() = default;
  virtual uint16_t getLedCount() const = 0;
  virtual RasterPoint getRasterPoint(int index, int length) const = 0;
};

#endif // RASTER_DISPLAY_HPP
