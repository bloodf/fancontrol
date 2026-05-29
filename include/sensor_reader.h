#pragma once

#include "config.h"

class SensorReader {
public:
    void begin();
    void update();

    float getTemperature() const { return _temperature; }
    float getHumidity() const { return _humidity; }
    bool isReady() const { return _ready; }
    bool hasError() const { return _error; }

private:
    float _temperature = 0.0f;
    float _humidity = 0.0f;
    float _tempSamples[SENSOR_AVERAGE_SAMPLES] = {};
    float _humSamples[SENSOR_AVERAGE_SAMPLES] = {};
    uint8_t _sampleIndex = 0;
    uint8_t _sampleCount = 0;
    uint32_t _lastRead = 0;
    bool _ready = false;
    bool _error = false;

    void addSample(float temp, float hum);
    float average(const float* samples, uint8_t count) const;
};
