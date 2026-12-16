#include "HollowCircleDisplay.hpp"
#include <cmath>

HollowCircleDisplay::HollowCircleDisplay(uint16_t ledsPerCircle, float radius)
    : ledsPerCircle(ledsPerCircle), radius(radius) {}

RasterPoint HollowCircleDisplay::getRasterPoint(int index, int length) const
{
  if (ledsPerCircle == 0 || length <= 0 || (length % ledsPerCircle) != 0)
  {
    return {static_cast<float>(index), 0.0f};
  }

  const int ledIndex = index % ledsPerCircle;

  return getLocalCirclePoint(ledIndex);
}

RasterPoint HollowCircleDisplay::getLocalCirclePoint(int ledIndex) const
{
  const float angle = (static_cast<float>(ledIndex) / static_cast<float>(ledsPerCircle)) * 2.0f * 3.14159265f;
  const float x = cosf(angle) * radius;
  const float y = sinf(angle) * radius;
  return {x, y};
}
