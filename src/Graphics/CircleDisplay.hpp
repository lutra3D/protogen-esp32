#ifndef CIRCLE_DISPLAY_HPP
#define CIRCLE_DISPLAY_HPP

#include <stdint.h>

struct RasterPoint
{
  float x;
  float y;
};

class CircleDisplay
{
public:
  virtual ~CircleDisplay() = default;
  virtual uint16_t getLedCount() const = 0;
  virtual RasterPoint getRasterPoint(int index, int length) const = 0;
};

#endif // CIRCLE_DISPLAY_HPP
