#pragma once

#include "config.h"

class OledDisplay {
public:
    bool begin();
    void update(float temperature, float humidity, uint16_t rpm,
                uint8_t speedPct, uint8_t targetPct, uint8_t manualPct,
                ControlMode mode, bool sensorError, bool wifiConnected,
                bool mqttConnected, bool menuOpen, uint8_t menuIndex,
                const char* activePreset);
    void showMessage(const char* line1, const char* line2 = nullptr);
    void showInfoLandscape(const char* title, const char* line1,
                           const char* line2 = nullptr, const char* line3 = nullptr);
    void clearHold();
    bool isHeld() const { return _hold; }
    bool isReady() const { return _ready; }

private:
    bool _ready = false;
    bool _hold = false;
    uint32_t _lastDraw = 0;
};
