// g++ -std=c++11 -pthread test/screen_frame_queue.cpp -o /tmp/frame_queue && /tmp/frame_queue
#include "../src/ScreenFrameQueue.hpp"
#include <cassert>

int main()
{
  ScreenFrameQueue queue;
  bool stopped = false;
  assert(!queue.take(stopped).pixels && !stopped);

  uint8_t first = 0;
  queue.push(&first, 1, false);
  auto rendering = queue.take(stopped);
  assert(rendering.pixels && !stopped);

  for (uint8_t i = 1; i <= 11; ++i) queue.push(&i, 1, i % 2);
  assert(rendering.pixels[0] == 0);
  for (uint8_t i = 2; i <= 11; ++i)
  {
    auto frame = queue.take(stopped);
    assert(frame.pixels && frame.pixels[0] == i && frame.runLengthEncoded == bool(i % 2) && !stopped);
  }
  assert(!queue.take(stopped).pixels && !stopped);

  queue.push(&first, 1, false);
  queue.stop();
  uint8_t next = 12;
  queue.push(&next, 1, true);
  auto restarted = queue.take(stopped);
  assert(stopped && restarted.pixels && restarted.pixels[0] == 12);
  assert(!queue.take(stopped).pixels && !stopped);
}
