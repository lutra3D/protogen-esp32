#include "FullCircleMatrixDisplay.hpp"

constexpr int FullCircleMatrixDisplay::rowStart[];

uint16_t FullCircleMatrixDisplay::getLedCount() const
{
  return ledCount;
}

RasterPoint FullCircleMatrixDisplay::getRasterPoint(int index, int length) const
{
  if (length <= 0 || length % ledCount != 0)
  {
    return {static_cast<float>(index), 0.0f};
  }

  const int ledIndex = index % ledCount;
  int row = 0;
  while (ledIndex >= rowStart[row + 1])
  {
    ++row;
  }

  const int rowWidth = rowStart[row + 1] - rowStart[row];
  const int offset = ledIndex - rowStart[row];
  // The top row starts on the left. The chain reverses direction on each row.
  const int columnInRow = row % 2 == 0 ? offset : rowWidth - 1 - offset;
  const int column = (matrixSize - rowWidth) / 2 + columnInRow;
  return {column - center, row - center};
}
