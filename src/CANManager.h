// CANManager library for Arduino
// initial release by Sylvain GARNAVAULT - 2025/04/27

#ifndef CANMANAGER_h
#define CANMANAGER_h

#include <Arduino.h>
#include <ESP32-TWAI-CAN.hpp>

// After a bus fault, the manager restarts the bus by itself (needs ESP32-TWAI-CAN 1.1.0 or newer)
// To do it yourself, write this at the top of the sketch, before any #include:
//   #define CANMANAGER_AUTO_RESTART false
#ifndef CANMANAGER_AUTO_RESTART
#define CANMANAGER_AUTO_RESTART true
#endif

class CanManager;


//--------------------------------------------------------------
// CAN Device: base class of everything that receives frames
//--------------------------------------------------------------

class CanDevice {
  public:
    // A new device belongs to no manager
    CanDevice() {}

    // A copy belongs to no manager either
    CanDevice(const CanDevice&) {}

    // Assigning to a device leaves it in its own manager
    CanDevice& operator=(const CanDevice&) { return *this; }

    // A destroyed device leaves its manager
    virtual ~CanDevice();

    // Handle a received frame: copy what you need, the frame does not last
    virtual void parseFrame(const CanFrame& frame) = 0;

    // CAN identifier of the device
    virtual uint16_t getId() const = 0;

    // Tell if a frame is for this device: override it for several or extended identifiers
    virtual bool acceptFrame(const CanFrame& frame) const;

  protected:
    // Manager of the device, nullptr if it has none
    CanManager* getManager() const;

  private:
    friend class CanManager;

    CanManager *_manager = nullptr;
    CanDevice *_next = nullptr;     // next device of the same manager
    bool _accepted = false;         // the current frame is still to be delivered
};


//--------------------------------------------------------------
// CAN Manager: reads the frames and gives them to its devices
//--------------------------------------------------------------

// Limits: single task only; never delete the manager inside parseFrame()
class CanManager {
  public:
    // Create a manager for a CAN bus
    CanManager(TwaiCAN *can = &ESP32Can, bool autoRestart = CANMANAGER_AUTO_RESTART);

    // The devices are released, not destroyed
    ~CanManager();

    // A device has only one manager, so a manager cannot be copied
    CanManager(const CanManager&) = delete;
    CanManager& operator=(const CanManager&) = delete;

    // Add a device from setup() or later, false if it is null or already has a manager
    bool addDevice(CanDevice* device);

    // Remove a device, false if it is not in this manager
    bool removeDevice(CanDevice* device);

    // Read all the queued frames, or wait up to timeout ms for a first one; returns how many were read
    // Inside parseFrame(), it does nothing and returns 0
    uint32_t readFrames(uint32_t timeout = 0);

  private:
    TwaiCAN *_can;
    bool _autoRestart;
    CanDevice *_first = nullptr;    // devices are linked in the order they were added
    bool _reading = false;          // readFrames() is running

    void restartBus();
    void dispatchFrame(const CanFrame& frame);
};


#endif // CANMANAGER_h
