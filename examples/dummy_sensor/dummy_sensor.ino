#include <CANManager.h>
#include "DummySensor.h"

CanManager manager;
DummySensor sensor(0x101);      // CAN identifier of the sensor

void setup() {
    Serial.begin(115200);
    ESP32Can.begin(TWAI_SPEED_500KBPS, 5, 4);       // speed, TX pin, RX pin
    manager.addDevice(&sensor);
}

void loop() {
    manager.readFrames();

    if (sensor.available()) {
        Serial.println(sensor.getValue());
    }
}
