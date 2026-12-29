# CANManager

Share one CAN bus between several devices, on an ESP32.

Only one part of a sketch can read a CAN bus: once a frame is read, it is gone. CANManager does this reading for everyone, and gives each frame to the devices it is meant for. You write one small class per kind of device: a sensor, a pump, a display.

## Status

- Compiled for ESP32, ESP32-S3, ESP32-C3, ESP32-C5 and ESP32-C6, with version 4.0.0 of the ESP32 boards package.
- Code checked, but not built, with version 2.0.17 of this package.
- Tested on a computer, with a simulated bus.
- Tested on two real boards, an ESP32-S3 that sends and an ESP32-C3 that receives. The frames arrive, and come back by themselves after CAN_H and CAN_L were shorted.
- These tests used ESP32-TWAI-CAN 1.1.0. **With version 1.0.1, CANManager was compiled but not tested on a real board.**
- **Not tested on a real ESP32-C5 or ESP32-C6 yet.** They use another Espressif driver.

## What you need

- An ESP32 with a CAN controller. Espressif calls it TWAI.
- A CAN transceiver, wired between the ESP32 and the bus.
- The ESP32 boards package, version 2.0 or newer.
- The [ESP32-TWAI-CAN](https://github.com/handmade0octopus/ESP32-TWAI-CAN) library. CANManager works with version 1.0.1, but **version 1.1.0 is needed to restart the bus after a fault**.

### Which version of ESP32-TWAI-CAN?

| | 1.0.1 | 1.1.0 or newer |
|---|---|---|
| Where to find it | Library Manager of the Arduino IDE | [GitHub](https://github.com/handmade0octopus/ESP32-TWAI-CAN) |
| Give the frames to the devices | yes | yes |
| Restart the bus after a fault | **no, you must reset the ESP32** | yes |
| ESP32-C5 and ESP32-S31 | no | yes |
| `manual_restart` and `bus_fault_test` examples | no | yes |

CANManager finds out which version is installed. There is nothing to set.

In December 2026, the Library Manager does not offer version 1.1.0 yet. To install it:

1. Remove ESP32-TWAI-CAN 1.0.1 if it is installed.
2. On the [GitHub page](https://github.com/handmade0octopus/ESP32-TWAI-CAN), choose **Code > Download ZIP**.
3. In the Arduino IDE, choose **Sketch > Include Library > Add .ZIP Library**.

Install CANManager the same way, from its [GitHub page](https://github.com/siteswapjuggler/CANManager).

## First sketch

This sketch reads a sensor that sends a number in the first two bytes of its frames.

```cpp
#include <CANManager.h>

class Sensor : public CanDevice {
  public:
    Sensor(uint16_t id) {
        _id = id;
    }

    // The manager uses it to find the frames of this sensor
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

CanManager manager;
Sensor sensor(0x101);

uint32_t lastPrint = 0;

void setup() {
    Serial.begin(115200);

    // Speed, TX pin, RX pin, size of the send queue, size of the receive queue
    if (!ESP32Can.begin(TWAI_SPEED_500KBPS, 5, 4, 20, 20)) {
        Serial.println("CAN bus failed to start");
    }

    manager.addDevice(&sensor);
}

void loop() {
    manager.readFrames();

    if (millis() - lastPrint >= 1000) {
        lastPrint = millis();
        Serial.println(sensor.getValue());
    }
}
```

## Rules

- **Create the manager and the devices as global variables**, outside any function. A device created inside `setup()` is destroyed when `setup()` ends, and gets no frames.
- **Call `addDevice()` in `setup()`**, once per device.
- **Call `readFrames()` in every `loop()`**, as often as possible.
- **Never call `ESP32Can.readFrame()` yourself.** The devices would not get that frame.
- **Ask for a larger receive queue.** Frames wait there between two calls to `readFrames()`, and new ones are lost when it is full. The driver keeps 5 frames by default; the examples ask for 20.
- **To send a frame**, use `ESP32Can.writeFrame()`.

## Choose the frames of a device

By default, a device gets the frames that carry the identifier returned by `getId()`. Only standard identifiers (11 bits) count. Remote requests (RTR), which carry no data, are ignored.

For anything else, override `acceptFrame()`. It returns `true` if the frame is for the device. This one uses two identifiers:

```cpp
bool acceptFrame(const CanFrame& frame) const override {
    if (frame.extd || frame.rtr) {
        return false;
    }
    return frame.identifier == 0x200 || frame.identifier == 0x201;
}
```

For an extended identifier (29 bits), check that `frame.extd` is set. The [several_identifiers](examples/several_identifiers/several_identifiers.ino) example shows both cases.

Several devices can accept the same frame: each of them gets it.

## Bus fault

**This part needs ESP32-TWAI-CAN 1.1.0 or newer.** With version 1.0.1, CANManager cannot restart the bus: after a bus fault, reset the ESP32. See [Which version of ESP32-TWAI-CAN?](#which-version-of-esp32-twai-can)

When sending fails too many times, for example because the cable is shorted, the CAN controller cuts itself off from the bus. This state is called "bus-off". The controller stays there, **even once the cable is repaired**, until the sketch restarts it.

### By default: nothing to do

CANManager restarts the bus by itself, inside `readFrames()`.

- It takes a few calls. If you give `readFrames()` a long `timeout`, the bus can need up to about twice that time to come back.
- Frames sent while the bus is off are lost, and `ESP32Can.writeFrame()` returns `false`.
- `ESP32Can.canState()` tells how the bus is doing: `TWAI_STATE_RUNNING`, `TWAI_STATE_BUS_OFF`, `TWAI_STATE_RECOVERING` or `TWAI_STATE_STOPPED`.

### Restart the bus yourself

Do this if the bus must not come back alone, for example to wait for someone to press a button.

First, write this line at the top of the sketch, **before any `#include`**:

```cpp
#define CANMANAGER_AUTO_RESTART false

#include <CANManager.h>
```

Then restart the bus in `loop()`. Both steps are needed, because some chips stop once they have recovered:

```cpp
void loop() {
    manager.readFrames();

    uint32_t state = ESP32Can.canState();
    if (state == TWAI_STATE_BUS_OFF) {
        ESP32Can.recover();     // add your own condition here
    } else if (state == TWAI_STATE_STOPPED) {
        ESP32Can.restart();
    }
}
```

The [manual_restart](examples/manual_restart/manual_restart.ino) example waits for a message from the Serial Monitor.

### Where the setting applies

The `#define` only applies to the managers **created in the file where you write it**. A manager created in the `.cpp` file of another library keeps the default setting, and still restarts the bus.

- To choose for one manager, wherever it is created: `CanManager manager(&ESP32Can, false);`
- With PlatformIO, this line in `platformio.ini` applies to the whole project: `build_flags = -D CANMANAGER_AUTO_RESTART=false`

## Functions

`CanManager` reads the bus:

| Function | What it does |
|---|---|
| `CanManager manager;` | Creates a manager for `ESP32Can`. |
| `CanManager manager(&ESP32Can, false);` | Same, and chooses if the manager restarts the bus after a fault. |
| `addDevice(&device)` | Adds a device. Returns `false` if it already has a manager. |
| `removeDevice(&device)` | Removes a device. Returns `false` if it is not in this manager. |
| `readFrames()` | Reads the waiting frames and gives them to the devices. Returns how many were read. |
| `readFrames(timeout)` | Same, but if no frame is waiting, waits for one, up to `timeout` milliseconds. |

`CanDevice` is the base of your own classes:

| Function | What it does |
|---|---|
| `getId()` | Returns the identifier of the device. You must write it. |
| `parseFrame(frame)` | Handles a received frame. You must write it. Copy what you need: the frame does not last. |
| `acceptFrame(frame)` | Tells if a frame is for this device. Override it if the identifier is not enough. |
| `getManager()` | Returns the manager of the device, or `nullptr`. For use inside your class. |

## Limits

- Classic CAN only, with 8 bytes per frame at most. No CAN FD.
- Use one manager per bus. Two managers would take frames from each other.
- Use the manager and its devices from a single FreeRTOS task. A sketch that does not create tasks has nothing to do.
- Inside `parseFrame()`, `readFrames()` does nothing and returns 0.
- Never destroy the manager inside `parseFrame()`.

## Examples

- [simple_device](examples/simple_device/simple_device.ino): read two sensors.
- [several_identifiers](examples/several_identifiers/several_identifiers.ino): a device with two identifiers, and one with an extended identifier.
- [manual_restart](examples/manual_restart/manual_restart.ino): restart the bus yourself after a fault. Needs ESP32-TWAI-CAN 1.1.0.
- [bus_fault_test](examples/bus_fault_test/bus_fault_test.ino): check on two boards that the bus comes back after a fault. The steps are at the top of the sketch. Needs ESP32-TWAI-CAN 1.1.0.

To write a library on top of CANManager, or to change CANManager itself, read [AGENTS.md](AGENTS.md).

## License

GNU General Public License, version 3. See [LICENSE](LICENSE).
