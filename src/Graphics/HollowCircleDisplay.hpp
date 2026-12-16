#ifndef HOLLOW_CIRCLE_DISPLAY_HPP
#define HOLLOW_CIRCLE_DISPLAY_HPP

#include "CircleDisplay.hpp"

class HollowCircleDisplay final : public CircleDisplay
{
public:
  HollowCircleDisplay(uint16_t ledsPerCircle, float radius);
  uint16_t getLedCount() const override { return ledsPerCircle; }
  RasterPoint getRasterPoint(int index, int length) const override;

private:
  const uint16_t ledsPerCircle;
  const float radius;

  RasterPoint getLocalCirclePoint(int ledIndex) const;
};

#endif // HOLLOW_CIRCLE_DISPLAY_HPP
