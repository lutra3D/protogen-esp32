#ifndef SNAKE_MATRIX_DISPLAY_HPP
#define SNAKE_MATRIX_DISPLAY_HPP

#include "RasterDisplay.hpp"

class SnakeMatrixDisplay final : public RasterDisplay
{
public:
  static constexpr uint16_t width = 16;
  static constexpr uint16_t height = 16;
  static constexpr uint16_t ledCount = width * height;

  uint16_t getLedCount() const override { return ledCount; }
  RasterPoint getRasterPoint(int index, int length) const override;

  static uint8_t getPixelIndex(uint8_t rowMajorIndex);

private:
  static int snakeColumn(int row, int column);
};

#endif // SNAKE_MATRIX_DISPLAY_HPP
