// CANManager library for Arduino
// initial release by Sylvain GARNAVAULT - 2025/04/27

#include "CANManager.h"

//--------------------------------------------------------------
// CAN Device
//--------------------------------------------------------------

CanDevice::~CanDevice() {
    if (_manager != nullptr) {
        _manager->removeDevice(this);
    }
}

bool CanDevice::acceptFrame(const CanFrame& frame) const {
    return !frame.extd && !frame.rtr && frame.identifier == getId();
}

CanManager* CanDevice::getManager() const {
    return _manager;
}

//--------------------------------------------------------------
// CAN Manager constructor/destructor
//--------------------------------------------------------------

CanManager::CanManager(TwaiCAN *can, bool autoRestart) {
    _can = can;
    _autoRestart = autoRestart;
}

CanManager::~CanManager() {
    while (_first != nullptr) {
        removeDevice(_first);
    }
}

//--------------------------------------------------------------
// CAN Manager methods
//--------------------------------------------------------------

bool CanManager::addDevice(CanDevice* device) {
    if (device == nullptr || device->_manager != nullptr) {
        return false;
    }
    device->_manager = this;

    if (_first == nullptr) {
        _first = device;
    } else {
        CanDevice *last = _first;
        while (last->_next != nullptr) {
            last = last->_next;
        }
        last->_next = device;
    }
    return true;
}

bool CanManager::removeDevice(CanDevice* device) {
    if (device == nullptr || device->_manager != this) {
        return false;
    }

    if (_first == device) {
        _first = device->_next;
    } else {
        CanDevice *previous = _first;
        while (previous->_next != device) {
            previous = previous->_next;
        }
        previous->_next = device->_next;
    }

    device->_manager = nullptr;
    device->_next = nullptr;
    device->_accepted = false;
    return true;
}

uint32_t CanManager::readFrames(uint32_t timeout) {
    // Called from parseFrame(): finish with the current frame first
    if (_reading) {
        return 0;
    }
    _reading = true;

    if (_autoRestart) {
        restartBus();
    }

    // Read only the frames already there: a busy bus must not block the sketch
    uint32_t maxFrames = _can->inRxQueue();
    if (maxFrames > 0) {
        timeout = 0;
    } else {
        maxFrames = 1;
    }

    uint32_t count = 0;
    while (count < maxFrames) {
        CanFrame rxFrame = {0};     // the driver does not always write all the data
        if (!_can->readFrame(rxFrame, timeout)) {
            break;
        }
        dispatchFrame(rxFrame);
        count++;
    }

    _reading = false;
    return count;
}

// After a bus fault, the controller stays off the bus until it is told to come back
void CanManager::restartBus() {
// Only ESP32-TWAI-CAN 1.1.0 or newer can do it: IRAM_ATTR_TWAI did not exist before
#ifdef IRAM_ATTR_TWAI
    uint32_t state = _can->canState();
    if (state == TWAI_STATE_BUS_OFF) {
        _can->recover();
    } else if (state == TWAI_STATE_STOPPED) {
        _can->restart();    // the older Espressif driver stops once recovered
    }
#endif
}

void CanManager::dispatchFrame(const CanFrame& frame) {
    // Choose the devices first: parseFrame() may add or remove some
    for (CanDevice *device = _first; device != nullptr; device = device->_next) {
        device->_accepted = device->acceptFrame(frame);
    }

    CanDevice *device = _first;
    while (device != nullptr) {
        if (device->_accepted) {
            device->_accepted = false;
            device->parseFrame(frame);
            device = _first;    // the list may have changed, start again
        } else {
            device = device->_next;
        }
    }
}
