#include "sensor_reader.h"
#include <DHT.h>

static DHT dht(PIN_DHT, DHT22);

void SensorReader::begin() {
    dht.begin();
}

void SensorReader::update() {
    if (millis() - _lastRead < SENSOR_READ_INTERVAL_MS) return;
    _lastRead = millis();

    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    if (isnan(temp) || isnan(hum)) {
        _error = true;
        return;
    }

    _error = false;
    addSample(temp, hum);

    _temperature = average(_tempSamples, _sampleCount);
    _humidity = average(_humSamples, _sampleCount);
    _ready = true;
}

void SensorReader::addSample(float temp, float hum) {
    _tempSamples[_sampleIndex] = temp;
    _humSamples[_sampleIndex] = hum;
    _sampleIndex = (_sampleIndex + 1) % SENSOR_AVERAGE_SAMPLES;
    if (_sampleCount < SENSOR_AVERAGE_SAMPLES) _sampleCount++;
}

float SensorReader::average(const float* samples, uint8_t count) const {
    if (count == 0) return 0.0f;
    float sum = 0.0f;
    for (uint8_t i = 0; i < count; i++) {
        sum += samples[i];
    }
    return sum / count;
}
