#pragma once

#include "config.h"
#include "fan_controller.h"
#include "sensor_reader.h"
#include "preset_manager.h"
#include "wifi_manager.h"
#include "mqtt_ha.h"

class WebServer {
public:
    void begin(FanController& fan, SensorReader& sensor,
               PresetManager& presets, WiFiManager& wifi,
               MqttHA& mqtt);
    void update();

private:
    FanController* _fan = nullptr;
    SensorReader* _sensor = nullptr;
    PresetManager* _presets = nullptr;
    WiFiManager* _wifi = nullptr;
    MqttHA* _mqtt = nullptr;
    uint32_t _lastSSE = 0;

    void setupRoutes();
    void setupAPI();
    void setupSSE();
    String buildStatusJSON();
};
