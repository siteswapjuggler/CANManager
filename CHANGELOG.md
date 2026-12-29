# Changelog

## 0.1.0 - 2026-12-29

First version. CANManager shares one CAN bus between several devices, on an ESP32.

- One reader for the whole bus: `readFrames()` reads the waiting frames and gives each one to the devices it is meant for.
- By default, a device gets the standard frames that carry its identifier. Override `acceptFrame()` to choose others, for example several identifiers or an extended one.
- After a bus fault, `readFrames()` restarts the bus by itself, with ESP32-TWAI-CAN 1.1.0 or newer. With version 1.0.1, reset the ESP32. To do it yourself, define `CANMANAGER_AUTO_RESTART` as `false` before any `#include`, or create the manager with `CanManager manager(&ESP32Can, false);`.
- Needs an ESP32 with a CAN controller, and the ESP32-TWAI-CAN library, version 1.0.1 or newer.

### Status

- Compiled for ESP32, ESP32-S3, ESP32-C3, ESP32-C5 and ESP32-C6, with version 4.0.0 of the ESP32 boards package.
- Code checked, but not built, with version 2.0.17 of this package.
- Tested on a computer, with a simulated bus.
- Tested on two real boards, an ESP32-S3 that sends and an ESP32-C3 that receives. The frames arrive, and come back by themselves after CAN_H and CAN_L were shorted.
- These tests used ESP32-TWAI-CAN 1.1.0. **With version 1.0.1, CANManager was compiled but not tested on a real board.**
- **Not tested on a real ESP32-C5 or ESP32-C6 yet.** They use another Espressif driver.
