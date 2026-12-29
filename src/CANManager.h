// CANManager library for Arduino
// initial release by Sylvain GARNAVAULT - 2025/04/27

#ifndef CANMANAGER_h
#define CANMANAGER_h

#include <Arduino.h>
#include <ESP32-TWAI-CAN.hpp>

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

// Limits: single task only; inside parseFrame(), never call readFrames() or delete the manager
class CanManager {
  public:
    // Create a manager for a CAN bus
    CanManager(TwaiCAN *can = &ESP32Can);

    // The devices are released, not destroyed
    ~CanManager();

    // A device has only one manager, so a manager cannot be copied
    CanManager(const CanManager&) = delete;
    CanManager& operator=(const CanManager&) = delete;

    // Add a device, false if it is null or already has a manager
    bool addDevice(CanDevice* device);

    // Remove a device, false if it is not in this manager
    bool removeDevice(CanDevice* device);

    // Read a frame and give it to each device that accepts it
    void readFrames();

  private:
    TwaiCAN *_can;
    CanDevice *_first = nullptr;    // devices are linked in the order they were added

    void dispatchFrame(const CanFrame& frame);
};


#endif // CANMANAGER_h
