#include "FanConfig.hpp"
#include "FanController.hpp"
#include "Model/Esp32Fan.hpp"
#include "Model/I2CFan.hpp"

constexpr int FanConfig::i2cChannel(int address, size_t preceding) {
  return preceding == 0 ? 0 : i2cChannel(address, preceding - 1) +
      (fanAt(preceding - 1).driver == Driver::Emc2302 && fanAt(preceding - 1).target == address ? 1 : 0);
}

constexpr int FanConfig::esp32FanCount(int64_t frequency, size_t length) {
  return length == 0 ? 0 : esp32FanCount(frequency, length - 1) +
      (fanAt(length - 1).driver == Driver::Esp32 && fanAt(length - 1).frequency == frequency ? 1 : 0);
}

// Adjacent LEDC channels share a timer. Keep each frequency's channels
// together and reserve a full pair for the last fan if its group is odd.
constexpr int FanConfig::esp32GroupSize(size_t index) {
  return fanAt(index).driver == Driver::Esp32 && esp32FanCount(fanAt(index).frequency, index) == 0
      ? 2 * ((esp32FanCount(fanAt(index).frequency, kFanCount) + 1) / 2)
      : 0;
}

constexpr int FanConfig::esp32GroupStart(int64_t frequency, size_t index) {
  return fanAt(index).driver == Driver::Esp32 && fanAt(index).frequency == frequency
      ? 0
      : esp32GroupSize(index) + esp32GroupStart(frequency, index + 1);
}

constexpr bool FanConfig::validPin(int pin) {
  return pin >= 0 && pin <= 33 && (pin < 6 || pin > 11) &&
      pin != 20 && pin != 24 && (pin < 28 || pin > 31) &&
      pin != PIN_SDA && pin != PIN_SCL;
}

constexpr bool FanConfig::consecutive(size_t length) {
  return length == 0 || (fanAt(length - 1).number == int(length) && consecutive(length - 1));
}

template<size_t Number>
Fan *FanConfig::makeFan() {
  constexpr Config fan = fanAt(Number - 1);
  constexpr bool local = fan.driver == Driver::Esp32;
  constexpr auto i2cFrequency = Emc2302FanDriver::pwmFrequency(fan.frequency);
  constexpr int output = local
      ? esp32GroupStart(fan.frequency) + esp32FanCount(fan.frequency, Number - 1)
      : i2cChannel(fan.target, Number - 1);
  static_assert(fan.name[0] != '\0', "Fan requires a nonempty name");
  static_assert(!local || validPin(fan.target), "Invalid ESP32 fan GPIO");
  static_assert(!local || !usesEsp32Pin(fan.target, Number - 1), "Duplicate fan GPIO");
  static_assert(local || (fan.target == 0x2E || fan.target == 0x2F),
                "EMC2302 requires 7-bit address 0x2E (-1) or 0x2F (-2)");
  static_assert(local || output < 2, "Exceeded EMC2302 PWM channels at this address");
  static_assert(!local || output < 16, "Exceeded ESP32 LEDC channels for the configured frequencies");
  static_assert(!local || (fan.frequency > 0 && fan.frequency <= UINT32_MAX),
                "ESP32 fan PWM frequency must be a positive number of Hz");
  static_assert(local || i2cFrequency.divider != 0,
                "EMC2302 PWM frequency must equal a nominal base divided by an integer from 1 to 255");
  static_assert(fan.minDuty >= 0 && fan.minDuty <= Fan::kMaxDutyCycle,
                "FanN_MinDuty must be between 0 and 255");

  if (local) {
    static Esp32Fan esp32Fan(fan.name, fan.minDuty,
                            {fan.target, output, fan.frequency});
    return &esp32Fan;
  }

  static I2CFan i2cFan(fan.name, fan.minDuty,
                       {fan.target, output, i2cFrequency, fan.driveMode});
  return &i2cFan;
}

FanController FanConfig::createController() {
  static_assert(consecutive(kFanCount), "List fans consecutively starting at Fan1");
#define FAN_INSTANCE(n, ...) makeFan<n>(),
  static Fan *const instances[] = { FAN_LIST(FAN_INSTANCE) };
#undef FAN_INSTANCE
  return FanController(instances, kFanCount);
}
