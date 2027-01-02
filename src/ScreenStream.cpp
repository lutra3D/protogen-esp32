#include "ScreenStream.hpp"

#include <cstdio>
#include <cstring>
#include <new>
#include "FaceDisplay/AnimationFaceDisplay.hpp"
#include "ScreenPacket.hpp"

namespace
{
constexpr unsigned long baudRate = 1000000;
constexpr uint8_t rxFifoThreshold = 64;
constexpr uint32_t frameTimeoutMs = 2500;
constexpr size_t replyLineCapacity = 48;
constexpr size_t usbPacketSize = 64;
}

ScreenStream::ScreenStream(HardwareSerial &serial, AnimationFaceDisplay &display, StateChanged onStateChanged)
    : serial_(serial), display_(display), onStateChanged_(onStateChanged)
{
}

void ScreenStream::begin()
{
  const size_t pixels = size_t(display_.width()) * display_.height();
  capacity_ = ScreenPacket::encodedCapacity(
      ScreenPacket::packedFrameSize(pixels) + ScreenPacket::headerSize + ScreenPacket::checksumSize);
  packet_.reset(new (std::nothrow) uint8_t[capacity_]);
  // The UART can receive the next packet while packet_ is used for rendering.
  if (packet_) serial_.setRxBufferSize(capacity_ + 128);
  serial_.begin(baudRate);
  // Leave room in the hardware FIFO for bytes arriving before the ISR runs.
  serial_.setRxFIFOFull(rxFifoThreshold);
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

  if (packet[2] != ScreenPacket::version)
  {
    if (command == ScreenPacket::Info && payloadSize == 0) sendReply(sequence, "ERROR");
    return;
  }

  if (command == ScreenPacket::Info && payloadSize == 0 && display_.displayReady())
  {
    char info[sizeof("INFO 65535 65535")];
    std::snprintf(info, sizeof(info), "INFO %u %u", unsigned(display_.width()), unsigned(display_.height()));
    sendReply(sequence, info);
    return;
  }

  if (command == ScreenPacket::Stop && payloadSize == 0)
  {
    stop();
    sendReply(sequence, "OK");
    return;
  }

  const uint8_t *payload = packet + ScreenPacket::headerSize;
  const size_t pixels = size_t(display_.width()) * display_.height();
  if (!display_.displayReady() || !ScreenPacket::validFrame(command, payload, payloadSize, pixels))
  {
    sendReply(sequence, "ERROR");
    return;
  }

  // Acknowledge the validated packet so the host can send one more frame
  // into the UART receive buffer while this frame is drawn from packet_.
  sendReply(sequence, "OK");
  display_.showScreenFrame(payload, command == ScreenPacket::RleFrame);
  lastFrameAt_ = millis();
  if (!active_)
  {
    active_ = true;
    onStateChanged_(true);
  }
}

void ScreenStream::sendReply(unsigned sequence, const char *result)
{
  uint8_t reply[replyLineCapacity + usbPacketSize];
  const int length = std::snprintf(reinterpret_cast<char *>(reply), replyLineCapacity,
      "\nPROTO-SCREEN %u %u %s\n", unsigned(ScreenPacket::version), sequence, result);
  if (length < 0 || size_t(length) >= replyLineCapacity) return;

  // Some CH34x bridges buffer UART data until a USB packet fills. Pad past
  // the final newline so the browser receives the whole line at any alignment.
  std::memset(reply + length, ' ', usbPacketSize);
  serial_.write(reply, length + usbPacketSize);
}

void ScreenStream::stop()
{
  if (!active_) return;
  active_ = false;
  display_.endScreenStream();
  onStateChanged_(false);
}
