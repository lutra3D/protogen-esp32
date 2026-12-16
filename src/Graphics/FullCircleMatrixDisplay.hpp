#ifndef FULL_CIRCLE_MATRIX_DISPLAY_HPP
#define FULL_CIRCLE_MATRIX_DISPLAY_HPP

#include "CircleDisplay.hpp"

class FullCircleMatrixDisplay final : public CircleDisplay
{
public:
  uint16_t getLedCount() const override;
  RasterPoint getRasterPoint(int index, int length) const override;

private:
  static constexpr int matrixSize = 10;
  // First LED index of each populated row, followed by the total LED count.
  static constexpr int rowStart[matrixSize + 1] = {0, 4, 12, 20, 30, 40, 50, 60, 68, 76, 80};
  static constexpr int ledCount = rowStart[matrixSize];
  static constexpr float center = (matrixSize - 1) / 2.0f;
};

#endif // FULL_CIRCLE_MATRIX_DISPLAY_HPP
