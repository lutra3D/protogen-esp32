#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <new>
#include <utility>

class ScreenFrameQueue
{
public:
  static constexpr size_t capacity = 10;

  struct Frame
  {
    std::unique_ptr<uint8_t[]> pixels;
    bool runLengthEncoded = false;
  };

  void push(const uint8_t *pixels, size_t size, bool runLengthEncoded)
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (count_ == capacity) popFront();

    // Allocate the payload size so compressed frames use less heap.
    std::unique_ptr<uint8_t[]> copy(new (std::nothrow) uint8_t[size]);
    if (!copy) return;
    std::memcpy(copy.get(), pixels, size);
    auto &frame = frames_[(head_ + count_) % capacity];
    frame.pixels = std::move(copy);
    frame.runLengthEncoded = runLengthEncoded;
    ++count_;
  }

  void stop()
  {
    std::lock_guard<std::mutex> lock(mutex_);
    while (count_) popFront();
    stopPending_ = true;
  }

  Frame take(bool &stopPending)
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stopPending = stopPending_;
    stopPending_ = false;
    return count_ ? popFront() : Frame{};
  }

private:
  Frame popFront()
  {
    Frame frame = std::move(frames_[head_]);
    head_ = (head_ + 1) % capacity;
    --count_;
    return frame;
  }

  std::mutex mutex_;
  std::array<Frame, capacity> frames_;
  size_t head_ = 0;
  size_t count_ = 0;
  bool stopPending_ = false;
};
