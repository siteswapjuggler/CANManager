// CANManager library for Arduino
// initial release by Sylvain GARNAVAULT - 2025/04/27

#include "CANManager.h"

//--------------------------------------------------------------
// CAN Manager constructor/destructor
//--------------------------------------------------------------

CanManager::CanManager(TwaiCAN *can) {
    _can = can;
}

CanManager::~CanManager() {
}

//--------------------------------------------------------------
// CAN Manager methods
//--------------------------------------------------------------

void CanManager::addDevice(CanDevice* device) {
    _devices.push_back(device);
}
  
void CanManager::readFrames() {
    CanFrame rxFrame = {0};
    _can->readFrame(rxFrame,0);

    for (auto device : _devices) {
        if (rxFrame.identifier == device->getId()) {
            device->parseFrame(rxFrame);
        }
    }
}