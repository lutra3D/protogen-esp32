#include "ScreenStream.hpp"

#include <new>
#include "FaceDisplay/AnimationFaceDisplay.hpp"
#include "ScreenPacket.hpp"

namespace
{
constexpr unsigned long baudRate = 460800;
constexpr uint32_t frameTimeoutMs = 2500;
}

ScreenStream::ScreenStream(HardwareSerial &serial, AnimationFaceDisplay &display)
    : serial_(serial), display_(display)
{
}

void ScreenStream::begin()
{
  const size_t pixels = size_t(display_.width()) * display_.height();
  capacity_ = ScreenPacket::encodedCapacity(pixels + ScreenPacket::headerSize + ScreenPacket::checksumSize);
  packet_.reset(new (std::nothrow) uint8_t[capacity_]);
  // Buffer a complete packet while the main loop updates the other displays.
  if (packet_) serial_.setRxBufferSize(capacity_ + 128);
  serial_.begin(baudRate);
  if (!packet_) serial_.println(F("[E] Could not allocate the USB screen buffer"));
}

bool ScreenStream::update()
{
  if (!packet_) return false;

  for (int available = serial_.available(); available > 0; --available)
  {
    const int byte = serial_.read();
    if (byte < 0) break;
    if (byte == 0)
    {
      if (!discarding_ && received_) handlePacket();
      received_ = 0;
      discarding_ = false;
    }
    else if (!discarding_)
    {
      if (received_ == capacity_) discarding_ = true;
      else packet_[received_++] = byte;
    }
  }

  if (active_ && millis() - lastFrameAt_ >= frameTimeoutMs) stop();
  return active_;
}

void ScreenStream::handlePacket()
{
  uint8_t *packet = packet_.get();
  const size_t size = ScreenPacket::decode(packet, received_);
  if (!ScreenPacket::valid(packet, size)) return;

  const uint8_t command = packet[3];
  const unsigned sequence = packet[4];
  const size_t payloadSize = size - ScreenPacket::headerSize - ScreenPacket::checksumSize;

  if (command == ScreenPacket::Info && payloadSize == 0 && display_.displayReady())
  {
    serial_.printf("\nPROTO-SCREEN %u %u INFO %u %u\n", unsigned(ScreenPacket::version),
                   sequence, unsigned(display_.width()), unsigned(display_.height()));
    return;
  }

  if (command == ScreenPacket::Stop && payloadSize == 0)
  {
    stop();
  }
  else
  {
    const uint8_t *payload = packet + ScreenPacket::headerSize;
    const size_t pixels = size_t(display_.width()) * display_.height();
    if (!display_.displayReady() || !ScreenPacket::validFrame(command, payload, payloadSize, pixels))
    {
      serial_.printf("\nPROTO-SCREEN %u %u ERROR\n", unsigned(ScreenPacket::version), sequence);
      return;
    }
    display_.showScreenFrame(payload, command == ScreenPacket::RleFrame);
    lastFrameAt_ = millis();
    active_ = true;
  }

  serial_.printf("\nPROTO-SCREEN %u %u OK\n", unsigned(ScreenPacket::version), sequence);
}

void ScreenStream::stop()
{
  if (!active_) return;
  active_ = false;
  display_.endScreenStream();
}
