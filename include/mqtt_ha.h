#pragma once

#include "config.h"
#include "fan_controller.h"
#include "sensor_reader.h"
#include "preset_manager.h"

class MqttHA {
public:
    void begin(FanController& fan, SensorReader& sensor,
               PresetManager& presets);
    void update();

    bool isConnected() const;
    MqttConfig getConfig() const { return _cfg; }
    void setConfig(const MqttConfig& cfg);

private:
    FanController* _fan = nullptr;
    SensorReader*  _sensor = nullptr;
    PresetManager* _presets = nullptr;

    MqttConfig _cfg = {};
    uint32_t _lastPublish = 0;
    uint32_t _lastReconnect = 0;
    bool _discoveryPublished = false;

    void loadConfig();
    void saveConfig();
    void connect();
    void publishDiscovery();
    void publishState();
    void onMessage(const char* topic, const uint8_t* payload, unsigned int len);

    String stateTopic() const;
    String cmdTopic(const char* what) const;
    String availTopic() const;
};
