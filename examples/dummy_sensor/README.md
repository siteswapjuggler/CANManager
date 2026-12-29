# Write a device class

A device class describes one kind of device on your CAN bus: a sensor, a pump, a display. [DummySensor.h](DummySensor.h) is a made-up one. Copy it next to your sketch, rename it, and change three things.

## 1. Which frames are for me?

`getId()` returns the CAN identifier of the device. The manager gives it the frames that carry this identifier.

```cpp
uint16_t getId() const override {
    return _id;
}
```

## 2. What do I do with a frame?

The manager calls `parseFrame()` for each of these frames. Check the length, then keep what you need: the frame does not last.

```cpp
void parseFrame(const CanFrame& frame) override {
    if (frame.data_length_code < 2) {
        return;
    }
    _value = ((uint16_t)frame.data[0] << 8) | frame.data[1];
    _available = true;
}
```

The documentation of your device tells what each byte means. Keep this function short, and do not call `readFrames()` in it.

## 3. What can the sketch ask me?

Add the functions you want, with the names you want. Here, `available()` and `getValue()`.

## Send a frame

A device can also send:

```cpp
void setSpeed(uint8_t speed) {
    CanFrame frame = {0};
    frame.identifier = _id;
    frame.data_length_code = 1;
    frame.data[0] = speed;
    ESP32Can.writeFrame(frame);
}
```

## Several identifiers, or an extended one

If `getId()` is not enough, add `acceptFrame()`. It returns `true` when the frame is for the device:

```cpp
bool acceptFrame(const CanFrame& frame) const override {
    if (frame.extd || frame.rtr) {
        return false;       // extended identifier, or request without data
    }
    return frame.identifier == 0x200 || frame.identifier == 0x201;
}
```

The [several_identifiers](../several_identifiers/several_identifiers.ino) example goes further.
