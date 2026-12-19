#include "SnakeMatrixDisplay.hpp"

int SnakeMatrixDisplay::snakeColumn(int row, int column)
{
  return row % 2 == 0 ? column : width - 1 - column;
}

uint8_t SnakeMatrixDisplay::getPixelIndex(uint8_t rowMajorIndex)
{
  const int row = rowMajorIndex / width;
  const int column = rowMajorIndex % width;
  return (height - 1 - row) * width + snakeColumn(row, column);
}

RasterPoint SnakeMatrixDisplay::getRasterPoint(int index, int length) const
{
  if (length <= 0 || length % ledCount != 0)
  {
    return {static_cast<float>(index), 0.0f};
  }

  const int ledIndex = index % ledCount;
  const int row = height - 1 - ledIndex / width;
  const int column = snakeColumn(row, ledIndex % width);
  return {column - (width - 1) / 2.0f, row - (height - 1) / 2.0f};
}
