// A made-up sensor: it sends a number in the first two bytes of its frames
// Copy this file to write your own device class

#pragma once

#include <CANManager.h>

class DummySensor : public CanDevice {
  public:
    DummySensor(uint16_t id) {
        _id = id;
    }

    // 1. Which frames are for me? The ones with this identifier
    uint16_t getId() const override {
        return _id;
    }

    // 2. What do I do with a frame? The manager calls this function
    void parseFrame(const CanFrame& frame) override {
        if (frame.data_length_code < 2) {
            return;     // too short to hold a value
        }
        _value = ((uint16_t)frame.data[0] << 8) | frame.data[1];
        _available = true;
    }

    // 3. What can the sketch ask me?
    bool available() const {
        return _available;
    }

    uint16_t getValue() {
        _available = false;
        return _value;
    }

  private:
    uint16_t _id;
    uint16_t _value = 0;
    bool _available = false;
};
