// CANManager example: read two sensors on the same CAN bus
// Each sensor sends a number in the first two bytes of its frames

#include <CANManager.h>

// Pins of the ESP32 wired to the CAN transceiver
const int8_t CAN_TX_PIN = 5;
const int8_t CAN_RX_PIN = 4;

//--------------------------------------------------------------
// Our device: it gets only the frames with its own identifier
//--------------------------------------------------------------

class Sensor : public CanDevice {
  public:
    Sensor(uint16_t id) {
        _id = id;
    }

    uint16_t getId() const override {
        return _id;
    }

    // Called by the manager for each frame of this sensor
    void parseFrame(const CanFrame& frame) override {
        if (frame.data_length_code < 2) {
            return;     // too short to hold a value
        }
        _value = ((uint16_t)frame.data[0] << 8) | frame.data[1];
    }

    uint16_t getValue() const {
        return _value;
    }

  private:
    uint16_t _id;
    uint16_t _value = 0;
};

//--------------------------------------------------------------
// Sketch
//--------------------------------------------------------------

CanManager manager;
Sensor sensorA(0x101);
Sensor sensorB(0x102);

uint32_t lastPrint = 0;

void setup() {
    Serial.begin(115200);

    // The queues keep up to 20 frames between two calls to readFrames()
    if (!ESP32Can.begin(TWAI_SPEED_500KBPS, CAN_TX_PIN, CAN_RX_PIN, 20, 20)) {
        Serial.println("CAN bus failed to start");
    }

    manager.addDevice(&sensorA);
    manager.addDevice(&sensorB);
}

void loop() {
    // Call it as often as possible, and never call ESP32Can.readFrame() yourself
    manager.readFrames();

    if (millis() - lastPrint >= 1000) {
        lastPrint = millis();
        Serial.printf("A: %u   B: %u\n", sensorA.getValue(), sensorB.getValue());
    }
}
