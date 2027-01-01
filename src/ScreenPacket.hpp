#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace ScreenPacket
{
constexpr uint8_t version = 1;
enum Command : uint8_t { Info = 1, RawFrame, RleFrame, Stop };
constexpr size_t headerSize = 5; // "PS", version, command, sequence
constexpr size_t checksumSize = 2;

inline size_t encodedCapacity(size_t decodedSize)
{
  return decodedSize + decodedSize / 254 + 1;
}

// Decode COBS in place. Zero bytes delimit packets on the wire.
inline size_t decode(uint8_t *packet, size_t size)
{
  size_t read = 0;
  size_t written = 0;
  while (read < size)
  {
    const uint8_t code = packet[read++];
    const size_t count = code - 1;
    if (!code || count > size - read) return 0;
    memmove(packet + written, packet + read, count);
    written += count;
    read += count;
    if (code != 255 && read < size) packet[written++] = 0;
  }
  return written;
}

inline uint16_t checksum(const uint8_t *packet, size_t size)
{
  uint16_t first = 0;
  uint16_t second = 0;
  for (size_t i = 0; i < size; ++i)
  {
    first = (first + packet[i]) % 255;
    second = (second + first) % 255;
  }
  return first | (second << 8);
}

inline bool valid(const uint8_t *packet, size_t size)
{
  if (size < headerSize + checksumSize ||
      packet[0] != 'P' || packet[1] != 'S' || packet[2] != version) return false;

  const size_t end = size - checksumSize;
  const uint16_t received = packet[end] | (packet[end + 1] << 8);
  return checksum(packet, end) == received;
}

inline bool validFrame(uint8_t command, const uint8_t *payload, size_t size, size_t pixels)
{
  if (command == RawFrame) return size == pixels;
  if (command != RleFrame || size % 2 || size > pixels) return false;

  size_t remaining = pixels;
  for (size_t i = 0; i < size; i += 2)
  {
    const uint8_t count = payload[i];
    if (!count || count > remaining) return false;
    remaining -= count;
  }
  return remaining == 0;
}
}
