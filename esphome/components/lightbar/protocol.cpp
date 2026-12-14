#include "protocol.h"

#include <cstring>

namespace esphome {
namespace lightbar {

static constexpr uint8_t PREAMBLE[] = {0x53, 0x39, 0x14, 0xDD, 0x1C, 0x49, 0x34, 0x12};

uint16_t checksum(const uint8_t *data, size_t length) {
  uint16_t crc = 0xfffe;
  for (size_t i = 0; i < length; i++) {
    crc ^= static_cast<uint16_t>(data[i]) << 8;
    for (int bit = 0; bit < 8; bit++)
      crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
  }
  return crc;
}

void encode_packet(const Packet &packet, uint8_t *data) {
  std::memcpy(data, PREAMBLE, sizeof(PREAMBLE));
  data[8] = packet.serial >> 16;
  data[9] = packet.serial >> 8;
  data[10] = packet.serial;
  data[11] = 0xff;
  data[12] = packet.sequence;
  data[13] = packet.command;
  data[14] = packet.options;
  const uint16_t crc = checksum(data, 15);
  data[15] = crc >> 8;
  data[16] = crc;
}

bool decode_packet(const uint8_t *raw, Packet &packet) {
  uint8_t data[PACKET_SIZE];
  data[0] = 0x50 | (raw[0] >> 5);
  for (size_t i = 1; i < PACKET_SIZE; i++)
    data[i] = static_cast<uint8_t>((raw[i - 1] << 3) | (raw[i] >> 5));
  if (std::memcmp(data, PREAMBLE, sizeof(PREAMBLE)) != 0 || data[11] != 0xff ||
      checksum(data, 15) != ((static_cast<uint16_t>(data[15]) << 8) | data[16]))
    return false;
  packet = {(static_cast<uint32_t>(data[8]) << 16) | (static_cast<uint32_t>(data[9]) << 8) | data[10],
            data[12], data[13], data[14]};
  return true;
}

const char *action_for_command(uint8_t command) {
  switch (command) {
    case 0x01: return "press";
    case 0x02: return "press_turn_clockwise";
    case 0x03: return "press_turn_counterclockwise";
    case 0x04: return "turn_clockwise";
    case 0x05: return "turn_counterclockwise";
    case 0x06: return "hold";
    default: return nullptr;
  }
}

}  // namespace lightbar
}  // namespace esphome
