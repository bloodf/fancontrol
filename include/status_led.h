#pragma once

#include <Arduino.h>

class StatusLed {
public:
    void begin();
    void update(bool pairingMode, bool connected);

private:
    bool _state = false;
    uint32_t _lastToggle = 0;

    void write(bool on);
};
