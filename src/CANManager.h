// CANManager library for Arduino
// initial release by Sylvain GARNAVAULT - 2025/04/27

#ifndef CANMANAGER_h
#define CANMANAGER_h

#include <vector>
#include <Print.h>
#include <Arduino.h>
#include <ESP32-TWAI-CAN.hpp>


class CanDevice {
  public:
      virtual void parseFrame(const CanFrame& frame) = 0;
      virtual uint16_t getId() const = 0;
};


class CanManager {
  public:
    CanManager(TwaiCAN *can = &ESP32Can);
    ~CanManager();

    void addDevice(CanDevice* device);
    void readFrames();

  private:
    TwaiCAN *_can;
    std::vector<CanDevice*> _devices;
};

#endif // CANMANAGER_h