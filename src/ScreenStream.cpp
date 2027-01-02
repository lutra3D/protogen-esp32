#include "ScreenStream.hpp"

#include <cstdio>
#include <cstring>
#include <new>
#include "FaceDisplay/AnimationFaceDisplay.hpp"
#include "ScreenPacket.hpp"

namespace
{
constexpr unsigned long baudRate = 921600;
constexpr uint8_t rxFifoThreshold = 64;
constexpr uint32_t frameTimeoutMs = 2500;
constexpr size_t replyLineCapacity = 48;
constexpr size_t usbPacketSize = 64;
}

ScreenStream::ScreenStream(HardwareSerial &serial, AnimationFaceDisplay &display)
    : serial_(serial), display_(display)
{
}

void ScreenStream::begin()
{
  const size_t pixels = size_t(display_.width()) * display_.height();
  capacity_ = ScreenPacket::encodedCapacity(
      ScreenPacket::packedFrameSize(pixels) + ScreenPacket::headerSize + ScreenPacket::checksumSize);
  packet_.reset(new (std::nothrow) uint8_t[capacity_]);
  // The UART buffers incoming bytes until its receive task runs.
  if (packet_) serial_.setRxBufferSize(capacity_ + 128);
  serial_.begin(baudRate);
  // Leave room in the hardware FIFO for bytes arriving before the ISR runs.
  serial_.setRxFIFOFull(rxFifoThreshold);
  if (!packet_) serial_.println(F("[E] Could not allocate the USB screen buffer"));
}

void ScreenStream::startReceiving()
{
  if (packet_) serial_.onReceive([this] { readPackets(); });
}

void ScreenStream::addStateListener(std::function<void(StreamingState)> listener)
{
  stateListeners_.push_back(std::move(listener));
}

void ScreenStream::readPackets()
{
  uint8_t bytes[128];
  while (const size_t size = serial_.read(bytes, sizeof(bytes)))
  {
    for (size_t i = 0; i < size; ++i)
    {
      const uint8_t byte = bytes[i];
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
  }
}

bool ScreenStream::update()
{
  // Service the queue immediately, with a bound so the main loop can update
  // the other hardware even if frames keep arriving during rendering.
  for (size_t i = 0; i < ScreenFrameQueue::capacity; ++i)
  {
    bool stopPending;
    auto frame = frames_.take(stopPending);
    if (stopPending) stop();
    if (!frame.pixels) break;
    setState(StreamingState::Active);
    display_.showScreenFrame(frame.pixels.get(), frame.runLengthEncoded);
    lastFrameAt_ = millis();
  }

  if (state_ == StreamingState::Active && millis() - lastFrameAt_ >= frameTimeoutMs) stop();
  return state_ == StreamingState::Active;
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
    frames_.stop();
    return;
  }

  const uint8_t *payload = packet + ScreenPacket::headerSize;
  const size_t pixels = size_t(display_.width()) * display_.height();
  if (display_.displayReady() && ScreenPacket::validFrame(command, payload, payloadSize, pixels))
    frames_.push(payload, payloadSize, command == ScreenPacket::RleFrame);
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

void ScreenStream::setState(StreamingState state)
{
  if (state_ == state) return;
  state_ = state;
  for (const auto &listener : stateListeners_) listener(state);
}

void ScreenStream::stop()
{
  if (state_ == StreamingState::Finished) return;
  display_.endScreenStream();
  setState(StreamingState::Finished);
}
