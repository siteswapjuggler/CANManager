// CANManager example: restart the CAN bus yourself after a fault
// The manager does it alone by default, so most sketches do not need this
// Needs ESP32-TWAI-CAN 1.1.0 or newer

// Must come before any #include
#define CANMANAGER_AUTO_RESTART false

#include <CANManager.h>

// Pins of the ESP32 wired to the CAN transceiver
const int8_t CAN_TX_PIN = 5;
const int8_t CAN_RX_PIN = 4;

CanManager manager;

bool busFault = false;

void setup() {
    Serial.begin(115200);

    if (!ESP32Can.begin(TWAI_SPEED_500KBPS, CAN_TX_PIN, CAN_RX_PIN, 20, 20)) {
        Serial.println("CAN bus failed to start");
    }

    // Add your devices here, as in the simple_device example
}

void loop() {
    manager.readFrames();
    checkBus();
}

// The bus is back after a few calls, not at once
void checkBus() {
    switch (ESP32Can.canState()) {
        case TWAI_STATE_BUS_OFF:
            if (!busFault) {
                busFault = true;
                Serial.println("CAN bus fault: send r to restart");
            }
            // Your own condition: here, wait for the user
            if (Serial.read() == 'r') {
                ESP32Can.recover();
            }
            break;

        case TWAI_STATE_STOPPED:
            ESP32Can.restart();     // some chips stop once recovered
            break;

        case TWAI_STATE_RUNNING:
            if (busFault) {
                busFault = false;
                Serial.println("CAN bus is back");
            }
            break;
    }
}
