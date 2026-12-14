#include "../esphome/components/lightbar/protocol.h"

#include <cassert>
#include <cstring>

using namespace esphome::lightbar;

int main() {
  const uint8_t expected[] = {0x53, 0x39, 0x14, 0xdd, 0x1c, 0x49, 0x34, 0x12, 0x01,
                              0xb9, 0x60, 0xff, 0x79, 0x01, 0x00, 0x38, 0x70};
  uint8_t encoded[PACKET_SIZE]{};
  encode_packet({0x01b960, 0x79, 0x01, 0x00}, encoded);
  assert(std::memcmp(encoded, expected, PACKET_SIZE) == 0);

  uint8_t raw[18]{};
  for (size_t i = 0; i < PACKET_SIZE; i++) {
    raw[i] |= static_cast<uint8_t>(encoded[i] << 5);
    if (i + 1 < PACKET_SIZE)
      raw[i] |= encoded[i + 1] >> 3;
  }
  Packet decoded{};
  assert(decode_packet(raw, decoded));
  assert(decoded.serial == 0x01b960);
  assert(decoded.sequence == 0x79);
  assert(decoded.command == 0x01);
  assert(decoded.options == 0);

  raw[10] ^= 0x20;
  assert(!decode_packet(raw, decoded));
  SequenceFilter filter;
  assert(filter.accept(255));
  assert(!filter.accept(255));
  assert(filter.accept(0));
  assert(!filter.accept(0));
  assert(filter.accept(255));
  assert(std::strcmp(action_for_command(0x01), "press") == 0);
  assert(std::strcmp(action_for_command(0x02), "press_turn_clockwise") == 0);
  assert(std::strcmp(action_for_command(0x03), "press_turn_counterclockwise") == 0);
  assert(std::strcmp(action_for_command(0x04), "turn_clockwise") == 0);
  assert(std::strcmp(action_for_command(0x05), "turn_counterclockwise") == 0);
  assert(std::strcmp(action_for_command(0x06), "hold") == 0);
  assert(action_for_command(0x07) == nullptr);
}
