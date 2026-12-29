# CANManager

Read a CAN bus with an ESP32, and share its frames between several devices.

```cpp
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
```

`readFrames()` reads the bus and gives each frame to the device it is meant for. Add as many devices as you want.

`DummySensor` is a made-up device. To write yours, follow [Write a device class](examples/dummy_sensor/README.md).

## Install

You need an ESP32, a CAN transceiver, and the [ESP32-TWAI-CAN](https://github.com/handmade0octopus/ESP32-TWAI-CAN) library. Two versions of it work:

| ESP32-TWAI-CAN | 1.0.1 | 1.1.0 |
|---|---|---|
| Where to find it | Library Manager of the Arduino IDE | [GitHub](https://github.com/handmade0octopus/ESP32-TWAI-CAN), with **Code > Download ZIP** |
| Share the frames between devices | yes | yes |
| Restart the bus after a fault | **no, reset the ESP32** | yes |
| ESP32-C5 and ESP32-S31 | no | yes |

CANManager detects the installed version by itself.

## Good to know

- Call `readFrames()` in every `loop()`, as often as possible.
- Never call `ESP32Can.readFrame()` yourself: the devices would miss that frame.
- Create the manager and the devices as global variables, and add the devices in `setup()`.
- If the bus is busy, ask for larger queues, 20 frames here: `ESP32Can.begin(TWAI_SPEED_500KBPS, 5, 4, 20, 20)`.

## Bus fault

When the cable is shorted, the ESP32 leaves the CAN bus. With ESP32-TWAI-CAN 1.1.0, CANManager brings it back by itself.

To do it yourself, write this line before any `#include`, and follow the [manual_restart](examples/manual_restart/manual_restart.ino) example:

```cpp
#define CANMANAGER_AUTO_RESTART false
```

## Examples

- [dummy_sensor](examples/dummy_sensor/dummy_sensor.ino): the sketch above.
- [several_identifiers](examples/several_identifiers/several_identifiers.ino): devices with two identifiers, or an extended one.
- [manual_restart](examples/manual_restart/manual_restart.ino): bring the bus back yourself. Needs ESP32-TWAI-CAN 1.1.0.
- [bus_fault_test](examples/bus_fault_test/bus_fault_test.ino): test a bus fault with two boards. Needs ESP32-TWAI-CAN 1.1.0.

## Status

Tested on an ESP32-S3 and an ESP32-C3, with ESP32-TWAI-CAN 1.1.0. Only compiled for ESP32, ESP32-C5 and ESP32-C6, and with version 1.0.1.

All the details are in [AGENTS.md](AGENTS.md), the technical reference. License: [GPL version 3](LICENSE).
