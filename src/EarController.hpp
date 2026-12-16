#ifndef EAR_CONTROLLER_HPP
#define EAR_CONTROLLER_HPP

#include <memory>
#include <mutex>
#include <vector>

#include "Graphics/RasterDisplay.hpp"
#include "LedBrightnessController.hpp"
#include "Model/Ear.hpp"
#include "Model/EmotionDefinition.hpp"

class EarController {
public:
  // The NeoPixel library stores the RGB buffer's byte count in a uint16_t.
  static constexpr uint16_t maxLedsPerOutput = UINT16_MAX / 3;

  explicit EarController(LedBrightnessController &brightnessController);
  ~EarController();

  bool addDisplay(std::unique_ptr<const RasterDisplay> display, uint8_t dataPin,
                  uint16_t chainLength, const char *name);
  bool begin();
  void setColor(Color color);
  void setGradient(Gradient gradient);
  void applyEmotionEarColor(const EmotionDefinition *emotion);
  Ear &getEar();
  void update();

private:
  class DisplayOutput;

  std::vector<std::unique_ptr<DisplayOutput>> displays_;
  std::mutex earMutex_;
  Ear ear_;
  LedBrightnessController &brightnessController_;
};

#endif // EAR_CONTROLLER_HPP
