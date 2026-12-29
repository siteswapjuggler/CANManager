# CANManager: technical reference

For developers and AI tools that use or change this library. Installation, first sketch and rules for sketches are in [README.md](README.md). How to write a device class is in [examples/dummy_sensor](examples/dummy_sensor/README.md). If this file and the code disagree, the code is right: fix this file.

## Role

CANManager is the only reader of a CAN bus. It takes the frames from the driver ([ESP32-TWAI-CAN](https://github.com/handmade0octopus/ESP32-TWAI-CAN) 1.0.1, or 1.1.0 and newer to restart the bus) and gives each one to the devices that accept it. It knows nothing about what the frames mean, and it does not send any: devices call `ESP32Can.writeFrame()`.

## Files

- `src/CANManager.h`: both classes and the `CANMANAGER_AUTO_RESTART` setting.
- `src/CANManager.cpp`: all the code.
- `examples/`: `dummy_sensor`, `several_identifiers`, `manual_restart`, and `bus_fault_test` to run on two real boards.
- `keywords.txt`: syntax coloring, separated by tabs.
- `library.properties` (Arduino) and `library.json` (PlatformIO): keep the same version number in both.

## Interface

```cpp
class CanManager {
    CanManager(TwaiCAN *can = &ESP32Can, bool autoRestart = CANMANAGER_AUTO_RESTART);
    bool addDevice(CanDevice* device);
    bool removeDevice(CanDevice* device);
    uint32_t readFrames(uint32_t timeout = 0);
};

class CanDevice {
    virtual void parseFrame(const CanFrame& frame) = 0;
    virtual uint16_t getId() const = 0;
    virtual bool acceptFrame(const CanFrame& frame) const;
  protected:
    CanManager* getManager() const;
};
```

- The manager stores pointers. It never creates, copies or destroys a device.
- A device has one manager at most. `addDevice()` returns `false` for `nullptr` or a device that already has one, even the same.
- A destroyed device leaves its manager. A destroyed manager releases its devices: `getManager()` then returns `nullptr`.
- A manager cannot be copied. A copied device belongs to no manager.
- The default `acceptFrame()` wants a standard identifier equal to `getId()`, and no RTR. An override does not have to use `getId()`.
- Nothing is protected against access from several tasks.
- One manager per bus: two would take frames from each other.
- Classic CAN only, 8 bytes per frame at most. No CAN FD.

## readFrames()

1. Called from `parseFrame()`, it returns 0 at once.
2. It takes one step to restart the bus if needed (see below).
3. If frames are waiting, it reads that number of frames at most and never waits. Frames that arrive meanwhile stay for the next call, so a busy bus cannot block the sketch.
4. If none is waiting, it waits up to `timeout` ms for one frame, and reads only that one.

It returns the number of frames read, accepted by a device or not.

## Delivery

For each frame, the manager first calls `acceptFrame()` on every device, then `parseFrame()` on those that accepted, in the order they were added.

- `parseFrame()` may add or remove any device, including its own. An added device starts with the next frame. A removed device gets nothing more, not even the current one.
- `acceptFrame()` must not add or remove devices.
- The frame passed to `parseFrame()` is only valid during the call.

## Bus restart

This needs ESP32-TWAI-CAN 1.1.0 or newer: version 1.0.1 has no `canState()`, `recover()` or `restart()`. The driver gives no version number, so `restartBus()` looks for `IRAM_ATTR_TWAI`, a macro that appeared in 1.1.0. Without it, `restartBus()` does nothing.

Unless `autoRestart` is `false`, each `readFrames()` call looks at `canState()` once, before reading. On `TWAI_STATE_BUS_OFF` it calls `recover()`, on `TWAI_STATE_STOPPED` it calls `restart()`, otherwise nothing.

There are two paths, because ESP32-TWAI-CAN chooses the Espressif driver for the chip when it is compiled:

- **Older driver**, for chips with one CAN controller (ESP32, S2, S3, C3, H2): once recovered, it stops and needs `restart()`. This takes two calls at least.
- **New driver**, for chips with several (C5, C6, P4, S31), with ESP-IDF 5.5 or newer: once recovered, it runs again by itself.

Good to know:

- While the cable stays shorted, each frame sent causes a new bus-off, and the manager restarts the bus each time.
- With a long `timeout`, the bus can need up to about twice that time to come back. Frames sent meanwhile are lost.
- The bus is not checked during a wait. If a fault happens during `readFrames(portMAX_DELAY)`, the bus never comes back.
- To stop the bus on purpose, call `ESP32Can.end()`: the manager leaves it stopped. After `twai_stop()`, with the older driver, it restarts the bus.
- Before `ESP32Can.begin()`, the state is also `TWAI_STATE_STOPPED`. `restart()` then fails without harm.
- With the new driver, `ESP32Can.begin()` ignores its filter, general and timing configurations.

**Why the setting is a default argument.** The Arduino IDE compiles the `.cpp` files of a library apart from the sketch, so a `#define` written in the sketch never reaches `CANManager.cpp`. A default argument is filled in where the manager is created, so the sketch decides. Never test `CANMANAGER_AUTO_RESTART` in `CANManager.cpp`.

**Where the setting applies.** Only to the managers created in the file that has the `#define`. A manager created in the `.cpp` of another library keeps the default setting. To choose for one manager, use `CanManager manager(&ESP32Can, false);`. With PlatformIO, `build_flags = -D CANMANAGER_AUTO_RESTART=false` applies to the whole project.

## Waiting for an answer inside a device

A device that sends a request can wait for its answer like this. `parseFrame()` sets `ready`; set it to `false` before sending the request.

```cpp
uint32_t start = millis(), spent;
while (!ready && getManager() && (spent = millis() - start) < timeout) {
    getManager()->readFrames(timeout - spent);
}
```

- The other devices keep getting their frames during the wait.
- Call `readFrames()` once before the request: a late answer to an earlier request must not pass for the new one.
- Compute `spent` once per turn, as above. With `timeout - (millis() - start)`, the result can go below zero and block for a very long time.
- Check `getManager()` on every turn: the device may be removed during the wait.
- Do not wait inside `parseFrame()`: `readFrames()` does nothing there, so the answer cannot arrive.

## Rules for changes

- No dynamic allocation: no `new`, `malloc`, `String` or `std::vector`. Devices are linked through their own `_next` pointer.
- Only `readFrames()` and the functions it calls use the driver.
- The public interface is stable. A renamed function keeps its old name as an alias.
- Follow the style of the file: `camelCase`, private members with a leading `_`, 4 spaces, `//------` section titles.
- Code, comments and documents in simple English. A comment says what the code does not.
- Every member variable gets an initial value.
- A new public function also goes in `README.md`, `keywords.txt` and this file.

## Before a release

- Compile with ESP32-TWAI-CAN 1.0.1 and with its newest version. The Library Manager installs 1.0.1 for now.
- Check that the newest version still defines `IRAM_ATTR_TWAI`. If not, CANManager compiles but no longer restarts the bus.

## Checking a change

From the folder of the library, compile for both driver paths:

```bash
arduino-cli compile -b esp32:esp32:esp32 --library . examples/dummy_sensor
arduino-cli compile -b esp32:esp32:esp32c6 --library . examples/dummy_sensor
```

Do the same for the other examples. The logic can be tested on a computer with a fake `Arduino.h` and a fake `ESP32-TWAI-CAN.hpp`; this repository has no such test. None of this replaces a test on real boards with `bus_fault_test`.
