// g++ -std=c++11 test/animation_stream.cpp -o /tmp/stream && /tmp/stream data/anims/*.anim
#include "../src/FaceDisplay/AnimationStream.hpp"
#include <cassert>
#include <fstream>
#include <vector>

struct Source
{
  std::vector<uint8_t> data;
  size_t pos = 0;
  size_t position() const { return pos; }
  size_t size() const { return data.size(); }
  size_t read(uint8_t *dst, size_t count)
  {
    count = std::min(count, size() - pos);
    if (count) memcpy(dst, data.data() + pos, count);
    pos += count;
    return count;
  }
};

bool play(Source &file, bool check = false)
{
  AnimationStream stream;
  for (int loop = 0; loop < 2; ++loop)
  {
    file.pos = 0;
    if (!stream.begin(file)) return false;
    int index = 0;
    while (!stream.finished())
    {
      uint32_t delay;
      if (!stream.frame(file, delay, [=](uint32_t offset, uint16_t width, uint8_t count, uint16_t color) {
            if (check)
              assert(!offset && width == 2 && count == 4 && color == (index ? 0xf800 : 0x001f));
          })) return false;
      if (check) assert(delay == (index ? 100u : 70u));
      ++index;
    }
    if (check) assert(index == 2);
  }
  return true;
}

int main(int argc, char **argv)
{
  Source file;
  file.data = {'P','A','N','1',2,0,2,0,2,0,7,0,4,31,0,0,0,4,0,248};
  assert(play(file, true));
  file.data[12] = 0;
  assert(!play(file));
  file.data[12] = 5;
  assert(!play(file));
  for (int i = 1; i < argc; ++i)
  {
    std::ifstream input(argv[i], std::ios::binary);
    file.data.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    assert(play(file));
    file.data.push_back(1);
    assert(!play(file));
    file.data.resize(file.size() - 2);
    assert(!play(file));
  }
}
