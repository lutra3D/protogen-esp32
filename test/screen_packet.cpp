// g++ -std=c++11 test/screen_packet.cpp -o /tmp/screen_packet && /tmp/screen_packet
#include "../src/ScreenPacket.hpp"
#include <cassert>
#include <vector>

int main()
{
  using namespace ScreenPacket;
  assert(packedFrameSize(128 * 32) == 6144);
  assert(packedFrameSize(3) == 5);

  uint8_t raw[] = {0x12, 0x3a, 0xbc, 0xde, 0xf0};
  assert(validFrame(RawFrame, raw, sizeof raw, 3));
  std::vector<uint16_t> colors;
  auto append = [&colors](uint16_t color, uint8_t count) { colors.insert(colors.end(), count, color); };
  decodeFrame(raw, 3, false, append);
  assert((colors == std::vector<uint16_t>{0x123, 0xabc, 0xdef}));
  assert(!validFrame(RawFrame, raw, sizeof raw - 1, 3));
  raw[4] = 0xf1;
  assert(!validFrame(RawFrame, raw, sizeof raw, 3));

  uint8_t runs[] = {255, 0xa2, 0xc0, 5, 0xa2, 0xc0, 3, 0xb2, 0xc0};
  assert(validFrame(RleFrame, runs, sizeof runs, 263));
  colors.clear();
  decodeFrame(runs, 263, true, append);
  std::vector<uint16_t> expected(260, 0xa2c);
  expected.insert(expected.end(), 3, 0xb2c);
  assert(colors == expected);
  assert(!validFrame(RleFrame, runs, sizeof runs, 262));
  assert(!validFrame(RleFrame, runs, sizeof runs, 264));
  assert(!validFrame(RleFrame, runs, sizeof runs - 1, 263));
  runs[0] = 0;
  assert(!validFrame(RleFrame, runs, sizeof runs, 263));
  runs[0] = 255;
  runs[8] = 0xc1;
  assert(!validFrame(RleFrame, runs, sizeof runs, 263));
}
