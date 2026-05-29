#pragma once

#include "config.h"

class WiFiManager {
public:
    void begin();
    void update();

    bool isConnected() const { return _connected; }
    bool isAPMode() const { return _apMode; }
    String getIP() const;

    void setCredentials(const char* ssid, const char* password);
    void clearCredentials();

private:
    bool _connected = false;
    bool _apMode = false;
    uint32_t _lastCheck = 0;

    void loadCredentials();
    void saveCredentials();
    void startAP();
    void connectSTA();
};
