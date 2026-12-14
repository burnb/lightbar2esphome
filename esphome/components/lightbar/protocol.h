#pragma once

#include <cstddef>
#include <cstdint>

namespace esphome {
namespace lightbar {

constexpr size_t PACKET_SIZE = 17;

struct Packet {
  uint32_t serial;
  uint8_t sequence;
  uint8_t command;
  uint8_t options;
};

class SequenceFilter {
 public:
  bool accept(uint8_t sequence) {
    if (this->initialized_ && this->last_ == sequence)
      return false;
    this->initialized_ = true;
    this->last_ = sequence;
    return true;
  }

 private:
  bool initialized_ = false;
  uint8_t last_ = 0;
};

uint16_t checksum(const uint8_t *data, size_t length);
void encode_packet(const Packet &packet, uint8_t *data);
bool decode_packet(const uint8_t *raw, Packet &packet);
const char *action_for_command(uint8_t command);

}  // namespace lightbar
}  // namespace esphome
