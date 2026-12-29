// CANManager test: check on real boards that the bus comes back after a fault
// Needs ESP32-TWAI-CAN 1.1.0 or newer
//
// You need two boards, each with a CAN transceiver
// Join CAN_H to CAN_H, CAN_L to CAN_L and GND to GND, with a 120 ohm resistor at each end
// Upload with BOARD = 1 on the first one, and BOARD = 2 on the second one
// Each board sends 10 frames per second and counts the frames of the other one
//
// 1. Open the Serial Monitor at 115200: "received" grows by 10 on each line
// 2. Join CAN_H and CAN_L with a wire: "BUS FAULT" appears
// 3. Remove the wire after a few seconds: "FRAMES ARE BACK" appears,
//    "received" grows again, "lost" and "faults" do not grow any more

// Write false to restart the bus yourself: send r in the Serial Monitor
#define CANMANAGER_AUTO_RESTART true

#include <CANManager.h>

const uint8_t BOARD = 1;

// Pins of the ESP32 wired to the CAN transceiver
const int8_t CAN_TX_PIN = 5;
const int8_t CAN_RX_PIN = 4;

//--------------------------------------------------------------
// The other board: its frames are numbered, to see the lost ones
//--------------------------------------------------------------

class OtherBoard : public CanDevice {
  public:
    uint32_t received = 0;
    uint32_t lost = 0;

    uint16_t getId() const override {
        return (BOARD == 1) ? 0x102 : 0x101;
    }

    void parseFrame(const CanFrame& frame) override {
        if (frame.data_length_code < 4) {
            return;
        }
        uint32_t number;
        memcpy(&number, frame.data, 4);

        // A smaller number means that the other board was reset
        if (received > 0 && number > _expected) {
            lost += number - _expected;
        }
        _expected = number + 1;
        received++;
    }

  private:
    uint32_t _expected = 0;
};

//--------------------------------------------------------------
// Sketch
//--------------------------------------------------------------

CanManager manager;
OtherBoard other;

uint32_t frameNumber = 0;
uint32_t lastSend = 0;
uint32_t lastPrint = 0;

uint32_t faults = 0;            // times the controller left the bus
uint32_t lastState = TWAI_STATE_RUNNING;
bool waitingFrames = false;     // a fault happened, no frame since
uint32_t receivedAtFault = 0;

void setup() {
    Serial.begin(115200);

    if (!ESP32Can.begin(TWAI_SPEED_500KBPS, CAN_TX_PIN, CAN_RX_PIN, 20, 20)) {
        Serial.println("CAN bus failed to start");
    }

    manager.addDevice(&other);
}

void loop() {
    manager.readFrames();
    sendFrame();
    checkBus();
    printStatus();
}

void sendFrame() {
    if (millis() - lastSend < 100) {
        return;
    }
    lastSend = millis();

    CanFrame frame = {0};
    frame.identifier = 0x100 + BOARD;
    frame.data_length_code = 4;
    memcpy(frame.data, &frameNumber, 4);
    ESP32Can.writeFrame(frame);
    frameNumber++;              // even if refused, so the other board counts it as lost
}

void checkBus() {
    uint32_t state = ESP32Can.canState();

    if (state != TWAI_STATE_RUNNING && lastState == TWAI_STATE_RUNNING) {
        faults++;
        receivedAtFault = other.received;
        if (!waitingFrames) {
            waitingFrames = true;
            Serial.println("*** BUS FAULT");
        }
    }
    lastState = state;

    if (waitingFrames && other.received >= receivedAtFault + 5) {
        waitingFrames = false;
        Serial.println("*** FRAMES ARE BACK");
    }

    if (!CANMANAGER_AUTO_RESTART) {
        if (state == TWAI_STATE_BUS_OFF && Serial.read() == 'r') {
            ESP32Can.recover();
        } else if (state == TWAI_STATE_STOPPED) {
            ESP32Can.restart();
        }
    }
}

void printStatus() {
    if (millis() - lastPrint < 1000) {
        return;
    }
    lastPrint = millis();

    const char* names[] = {"stopped", "running", "bus-off", "recovering"};
    Serial.print(names[ESP32Can.canState() & 3]);
    Serial.print("   received: ");
    Serial.print(other.received);
    Serial.print("   lost: ");
    Serial.print(other.lost);
    Serial.print("   faults: ");
    Serial.print(faults);
    Serial.print("   send errors: ");
    Serial.println(ESP32Can.txErrorCounter());
}
