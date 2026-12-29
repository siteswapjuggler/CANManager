// CANManager example: choose the frames that a device receives
// By default, a device gets the standard frames that carry its identifier
// Override acceptFrame() for anything else

#include <CANManager.h>

// Pins of the ESP32 wired to the CAN transceiver
const int8_t CAN_TX_PIN = 5;
const int8_t CAN_RX_PIN = 4;

//--------------------------------------------------------------
// A device that uses two identifiers: values on id, errors on id + 1
//--------------------------------------------------------------

class Pump : public CanDevice {
  public:
    Pump(uint16_t id) {
        _id = id;
    }

    uint16_t getId() const override {
        return _id;
    }

    bool acceptFrame(const CanFrame& frame) const override {
        if (frame.extd || frame.rtr) {
            return false;
        }
        return frame.identifier == _id || frame.identifier == _id + 1u;
    }

    void parseFrame(const CanFrame& frame) override {
        if (frame.data_length_code < 1) {
            return;
        }
        if (frame.identifier == _id) {
            Serial.printf("Pump flow: %u\n", frame.data[0]);
        } else {
            Serial.printf("Pump error: %u\n", frame.data[0]);
        }
    }

  private:
    uint16_t _id;
};

//--------------------------------------------------------------
// A device that uses an extended identifier (29 bits)
//--------------------------------------------------------------

class Display : public CanDevice {
  public:
    // Required, but not used here: acceptFrame() does not call it
    uint16_t getId() const override {
        return 0;
    }

    bool acceptFrame(const CanFrame& frame) const override {
        return frame.extd && !frame.rtr && frame.identifier == 0x18DA10F1;
    }

    void parseFrame(const CanFrame& frame) override {
        Serial.printf("Display: %u bytes\n", frame.data_length_code);
    }
};

//--------------------------------------------------------------
// Sketch
//--------------------------------------------------------------

CanManager manager;
Pump pump(0x200);
Display display;

void setup() {
    Serial.begin(115200);

    if (!ESP32Can.begin(TWAI_SPEED_500KBPS, CAN_TX_PIN, CAN_RX_PIN, 20, 20)) {
        Serial.println("CAN bus failed to start");
    }

    manager.addDevice(&pump);
    manager.addDevice(&display);
}

void loop() {
    manager.readFrames();
}
