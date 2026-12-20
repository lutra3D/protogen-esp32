#include "DisplayConfig.hpp"

#include "Graphics/HollowCircleDisplay.hpp"

std::unique_ptr<const RasterDisplay> DisplayConfig::createLayout() const {
  switch (layout_) {
    case DisplayLayout::HollowCircle:
      return std::unique_ptr<const RasterDisplay>(new HollowCircleDisplay(ledsPerCircle_, radius_));
    case DisplayLayout::FullCircle:
      return std::unique_ptr<const RasterDisplay>(new FullCircleMatrixDisplay());
    case DisplayLayout::SnakeMatrix:
      return std::unique_ptr<const RasterDisplay>(new SnakeMatrixDisplay());
    case DisplayLayout::Invalid:
      return nullptr;
  }

  return nullptr;
}
