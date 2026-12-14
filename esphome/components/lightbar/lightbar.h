#pragma once

#include <RF24.h>
#include <deque>
#include <map>
#include <vector>

#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "esphome/components/light/light_output.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "protocol.h"

namespace esphome {
namespace lightbar {

class LightbarRemote;

class LightbarRadio : public Component {
 public:
  LightbarRadio(uint8_t ce, uint8_t csn) : radio_(ce, csn) {}
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }
  void register_remote(LightbarRemote *remote) { this->remotes_.push_back(remote); }
  void send(uint32_t serial, uint8_t command, uint8_t options = 0);

 protected:
  RF24 radio_;
  std::vector<LightbarRemote *> remotes_;
  std::map<uint32_t, uint8_t> sequences_;
  std::deque<Packet> queue_;
  uint8_t outgoing_[PACKET_SIZE]{};
  uint8_t repeats_ = 0;
  uint32_t last_send_ = 0;
};

class LightbarOutput : public Component, public light::LightOutput {
 public:
  void set_parent(LightbarRadio *parent) { this->parent_ = parent; }
  void set_serial(uint32_t serial) { this->serial_ = serial; }
  light::LightTraits get_traits() override;
  void write_state(light::LightState *state) override;
  void toggle_reported_state(light::LightState *state);
  void pair() { this->parent_->send(this->serial_, 0x06); }

 protected:
  LightbarRadio *parent_;
  uint32_t serial_;
  bool on_ = false;
  int brightness_ = -1;
  int temperature_ = -1;
};

class LightbarRemote : public Component, public text_sensor::TextSensor {
 public:
  void set_parent(LightbarRadio *parent) { this->parent_ = parent; }
  void set_serial(uint32_t serial) { this->serial_ = serial; }
  void setup() override { this->parent_->register_remote(this); }
  uint32_t serial() const { return this->serial_; }
  void receive(const Packet &packet);
  void add_action_callback(std::function<void(std::string)> callback) {
    this->callbacks_.add(std::move(callback));
  }

 protected:
  LightbarRadio *parent_;
  uint32_t serial_;
  SequenceFilter sequence_filter_;
  CallbackManager<void(std::string)> callbacks_;
};

class RemoteActionTrigger : public Trigger<std::string> {
 public:
  explicit RemoteActionTrigger(LightbarRemote *remote) {
    remote->add_action_callback([this](std::string action) { this->trigger(action); });
  }
};

}  // namespace lightbar
}  // namespace esphome
