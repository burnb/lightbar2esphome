#include "lightbar.h"

#include <algorithm>
#include <cmath>

#include "esphome/core/log.h"

namespace esphome {
namespace lightbar {

static const char *const TAG = "lightbar";
static constexpr uint64_t ADDRESS = 0xAAAAAAAAAAAAULL;

void LightbarRadio::setup() {
  if (!this->radio_.begin()) {
    ESP_LOGE(TAG, "nRF24 not responding; check wiring and power");
    this->mark_failed();
    return;
  }
  this->radio_.openReadingPipe(0, ADDRESS);
  this->radio_.setChannel(68);
  this->radio_.setDataRate(RF24_2MBPS);
  this->radio_.disableCRC();
  this->radio_.disableDynamicPayloads();
  this->radio_.setPayloadSize(PACKET_SIZE);
  this->radio_.setAutoAck(false);
  this->radio_.setRetries(15, 15);
  this->radio_.openWritingPipe(ADDRESS);
  this->radio_.startListening();
}

void LightbarRadio::dump_config() {
  ESP_LOGCONFIG(TAG, "Xiaomi light bar radio (nRF24)");
}

void LightbarRadio::send(uint32_t serial, uint8_t command, uint8_t options) {
  if (this->is_failed()) {
    ESP_LOGE(TAG, "Cannot send command: radio is unavailable");
    return;
  }
  this->queue_.push_back({serial, ++this->sequences_[serial], command, options});
}

void LightbarRadio::loop() {
  if (this->repeats_ != 0) {
    if (millis() - this->last_send_ < 10)
      return;
    this->radio_.write(this->outgoing_, sizeof(this->outgoing_), true);
    this->last_send_ = millis();
    if (--this->repeats_ == 0)
      this->radio_.startListening();
    return;
  }
  if (!this->queue_.empty()) {
    encode_packet(this->queue_.front(), this->outgoing_);
    this->queue_.pop_front();
    this->radio_.stopListening();
    this->repeats_ = 20;
    this->last_send_ = millis() - 10;
    return;
  }
  while (this->radio_.available()) {
    uint8_t raw[18]{};
    this->radio_.read(raw, sizeof(raw));
    Packet packet{};
    if (!decode_packet(raw, packet))
      continue;
    bool found = false;
    for (auto *remote : this->remotes_) {
      if (remote->serial() == packet.serial) {
        found = true;
        remote->receive(packet);
      }
    }
    if (!found)
      ESP_LOGI(TAG, "Unknown remote serial: 0x%06X", static_cast<unsigned>(packet.serial));
  }
}

light::LightTraits LightbarOutput::get_traits() {
  light::LightTraits traits;
  traits.set_supported_color_modes({light::ColorMode::COLOR_TEMPERATURE});
  traits.set_min_mireds(153);
  traits.set_max_mireds(370);
  return traits;
}

void LightbarOutput::write_state(light::LightState *state) {
  const bool on = state->current_values.is_on();
  if (on != this->on_) {
    this->parent_->send(this->serial_, 0x01);
    this->on_ = on;
  }
  if (!on)
    return;
  const int brightness = std::max(0, std::min(15, static_cast<int>(std::round(state->current_values.get_brightness() * 15))));
  const float mireds = std::max(153.0f, std::min(370.0f, state->current_values.get_color_temperature()));
  const int temperature = static_cast<int>(std::round((370.0f - mireds) * 15 / (370 - 153)));
  if (brightness != this->brightness_) {
    this->parent_->send(this->serial_, 0x05, 0xf0);
    this->parent_->send(this->serial_, 0x04, brightness);
    this->brightness_ = brightness;
  }
  if (temperature != this->temperature_) {
    this->parent_->send(this->serial_, 0x02, 0xf0);
    this->parent_->send(this->serial_, 0x03, temperature);
    this->temperature_ = temperature;
  }
}

void LightbarOutput::toggle_reported_state(light::LightState *state) {
  auto values = state->remote_values;
  const bool previous_on = this->on_;
  this->on_ = !values.is_on();
  values.set_state(this->on_);
  if (!state->set_external_state(values)) {
    this->on_ = previous_on;
    ESP_LOGW(TAG, "Cannot toggle reported light state while a write or transition is pending");
  }
}

void LightbarRemote::receive(const Packet &packet) {
  if (!this->sequence_filter_.accept(packet.sequence))
    return;
  const char *action = action_for_command(packet.command);
  if (action == nullptr)
    return;
  ESP_LOGD(TAG, "Remote 0x%06X: %s", static_cast<unsigned>(this->serial_), action);
  this->publish_state(action);
  this->callbacks_.call(action);
  this->set_timeout("clear_action", 200, [this]() { this->publish_state(""); });
}

}  // namespace lightbar
}  // namespace esphome
