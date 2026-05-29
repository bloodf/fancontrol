#include "fan_controller.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <math.h>

static const char* DYN_CFG_PATH = "/dynamic.json";
static volatile uint32_t tachPulseCount = 0;

static bool closeTo(float a, float b) {
    return fabsf(a - b) < 0.01f;
}

static bool isLegacyAggressiveDefault(const DynamicConfig& d) {
    return closeTo(d.minTempC, 20.0f) &&
           closeTo(d.maxTempC, 38.0f) &&
           closeTo(d.targetC, 26.0f) &&
           d.minSpeed == 25 &&
           d.maxSpeed == 100 &&
           closeTo(d.exponent, 0.9f) &&
           closeTo(d.hysteresisC, 0.5f) &&
           d.rampStep == 3;
}

static bool isPreviousSmoothDefault(const DynamicConfig& d) {
    return closeTo(d.minTempC, DYN_DEFAULT_MIN_TEMP_C) &&
           closeTo(d.maxTempC, DYN_DEFAULT_MAX_TEMP_C) &&
           closeTo(d.targetC, DYN_DEFAULT_TARGET_C) &&
           d.minSpeed == DYN_DEFAULT_MIN_SPEED &&
           d.maxSpeed == DYN_DEFAULT_MAX_SPEED &&
           closeTo(d.exponent, DYN_DEFAULT_EXPONENT) &&
           closeTo(d.hysteresisC, DYN_DEFAULT_HYSTERESIS) &&
           d.rampStep == 2;
}

static void IRAM_ATTR tachISR() {
    tachPulseCount = tachPulseCount + 1;
}

void FanController::begin() {
    ledcAttach(PIN_FAN_PWM, PWM_FREQ, PWM_RESOLUTION);

    pinMode(PIN_FAN_TACH, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(PIN_FAN_TACH), tachISR, FALLING);

    loadDynamic();
    applySpeed(0);
}

void FanController::update(float temperature, float humidity) {
    calculateRPM();

    if (millis() - _lastUpdate < FAN_UPDATE_INTERVAL_MS) return;
    _lastUpdate = millis();

    uint8_t want = _currentSpeed;
    switch (_mode) {
        case ControlMode::MANUAL:
            want = _manualSpeed;
            break;
        case ControlMode::DYNAMIC:
            want = dynamicSpeed(temperature);
            break;
        case ControlMode::AUTO_TEMP:
            want = interpolateCurve(_tempCurve, _tempCurveSize, temperature);
            break;
        case ControlMode::AUTO_HUMIDITY:
            want = interpolateCurve(_humidityCurve, _humidityCurveSize, humidity);
            break;
        case ControlMode::AUTO_COMBINED: {
            uint8_t t = interpolateCurve(_tempCurve, _tempCurveSize, temperature);
            uint8_t h = interpolateCurve(_humidityCurve, _humidityCurveSize, humidity);
            want = (t > h) ? t : h;
            break;
        }
    }
    _targetSpeed = want;

    // Kickstart: if going from stopped to spinning, full PWM briefly to break static friction.
    uint32_t now = millis();
    if (want > 0 && _currentSpeed == 0 && _kickUntil == 0) {
        _kickUntil = now + FAN_KICKSTART_MS;
        applySpeed(FAN_KICKSTART_PCT);
        return;
    }
    if (_kickUntil != 0) {
        if (now < _kickUntil) { applySpeed(FAN_KICKSTART_PCT); return; }
        _kickUntil = 0;
        applySpeed(want); // snap to target after kick (skip ramp once)
        return;
    }

    rampToward(want);
}

void FanController::setManualSpeed(uint8_t speed) {
    _manualSpeed = (speed > 100) ? 100 : speed;
}

void FanController::setTempCurve(const CurvePoint* points, uint8_t count) {
    uint8_t n = min(count, (uint8_t)MAX_CURVE_POINTS);
    memcpy(_tempCurve, points, n * sizeof(CurvePoint));
    _tempCurveSize = n;
}

void FanController::setHumidityCurve(const CurvePoint* points, uint8_t count) {
    uint8_t n = min(count, (uint8_t)MAX_CURVE_POINTS);
    memcpy(_humidityCurve, points, n * sizeof(CurvePoint));
    _humidityCurveSize = n;
}

void FanController::setDynamicConfig(const DynamicConfig& cfg) {
    _dyn = cfg;
    if (_dyn.maxTempC <= _dyn.minTempC) _dyn.maxTempC = _dyn.minTempC + 1.0f;
    if (_dyn.targetC < _dyn.minTempC) _dyn.targetC = _dyn.minTempC;
    if (_dyn.targetC > _dyn.maxTempC) _dyn.targetC = _dyn.maxTempC;
    if (_dyn.minSpeed > 100) _dyn.minSpeed = 100;
    if (_dyn.maxSpeed > 100) _dyn.maxSpeed = 100;
    if (_dyn.maxSpeed < _dyn.minSpeed) _dyn.maxSpeed = _dyn.minSpeed;
    if (_dyn.exponent < 0.2f) _dyn.exponent = 0.2f;
    if (_dyn.exponent > 5.0f) _dyn.exponent = 5.0f;
    if (_dyn.rampStep == 0) _dyn.rampStep = 1;
    saveDynamic();
}

void FanController::rampToward(uint8_t target) {
    if (target == _currentSpeed) return;
    int diff = (int)target - (int)_currentSpeed;
    uint8_t step = _dyn.rampStep ? _dyn.rampStep : 1;
    if (diff > step)      applySpeed(_currentSpeed + step);
    else if (diff < -step) applySpeed(_currentSpeed - step);
    else                  applySpeed(target);
}

void FanController::applySpeed(uint8_t speed) {
    _currentSpeed = (speed > 100) ? 100 : speed;
    uint32_t duty = map(_currentSpeed, 0, 100, 0, 255);
    ledcWrite(PIN_FAN_PWM, duty);
}

uint8_t FanController::dynamicSpeed(float temperature) {
    float tMin = _dyn.minTempC;
    float tMax = _dyn.maxTempC;
    float rampStart = _dyn.targetC + _dyn.hysteresisC;

    if (temperature <= tMin) return _dyn.minSpeed;
    if (temperature >= tMax) return _dyn.maxSpeed;

    if (rampStart < tMin) rampStart = tMin;
    if (rampStart > (tMax - 0.1f)) rampStart = tMax - 0.1f;
    if (temperature <= rampStart) return _dyn.minSpeed;

    float norm = (temperature - rampStart) / (tMax - rampStart);
    if (norm < 0) norm = 0; else if (norm > 1) norm = 1;
    float smooth = norm * norm * (3.0f - (2.0f * norm));
    float curved = powf(smooth, _dyn.exponent);
    float range  = (float)(_dyn.maxSpeed - _dyn.minSpeed);
    int   val    = (int)(_dyn.minSpeed + curved * range + 0.5f);
    if (val < _dyn.minSpeed) val = _dyn.minSpeed;
    if (val > _dyn.maxSpeed) val = _dyn.maxSpeed;
    return (uint8_t)val;
}

uint8_t FanController::interpolateCurve(const CurvePoint* curve, uint8_t size, float value) const {
    if (size == 0) return 0;
    if (value <= curve[0].trigger) return curve[0].speed;
    if (value >= curve[size - 1].trigger) return curve[size - 1].speed;

    for (uint8_t i = 0; i < size - 1; i++) {
        if (value >= curve[i].trigger && value <= curve[i + 1].trigger) {
            float range = curve[i + 1].trigger - curve[i].trigger;
            float pos = (value - curve[i].trigger) / range;
            return curve[i].speed + (uint8_t)(pos * (curve[i + 1].speed - curve[i].speed));
        }
    }
    return curve[size - 1].speed;
}

void FanController::calculateRPM() {
    if (millis() - _lastTachCalc < TACH_CALC_INTERVAL_MS) return;

    noInterrupts();
    uint32_t pulses = tachPulseCount;
    tachPulseCount = 0;
    interrupts();

    uint32_t elapsed = millis() - _lastTachCalc;
    _lastTachCalc = millis();
    if (elapsed == 0) return;

    _rpm = (uint16_t)((pulses * 60000UL) / (elapsed * TACH_PULSES_PER_REV));
}

void FanController::loadDynamic() {
    if (!LittleFS.exists(DYN_CFG_PATH)) return;
    File f = LittleFS.open(DYN_CFG_PATH, "r");
    if (!f) return;
    bool loaded = false;
    JsonDocument doc;
    if (!deserializeJson(doc, f)) {
        _dyn.minTempC    = doc["minTempC"]   | DYN_DEFAULT_MIN_TEMP_C;
        _dyn.maxTempC    = doc["maxTempC"]   | DYN_DEFAULT_MAX_TEMP_C;
        _dyn.targetC     = doc["targetC"]    | DYN_DEFAULT_TARGET_C;
        _dyn.minSpeed    = doc["minSpeed"]   | DYN_DEFAULT_MIN_SPEED;
        _dyn.maxSpeed    = doc["maxSpeed"]   | DYN_DEFAULT_MAX_SPEED;
        _dyn.exponent    = doc["exponent"]   | DYN_DEFAULT_EXPONENT;
        _dyn.hysteresisC = doc["hysteresisC"]| DYN_DEFAULT_HYSTERESIS;
        _dyn.rampStep    = doc["rampStep"]   | DYN_DEFAULT_RAMP_STEP;
        loaded = true;
    }
    f.close();

    if (loaded && (isLegacyAggressiveDefault(_dyn) || isPreviousSmoothDefault(_dyn))) {
        _dyn = {
            DYN_DEFAULT_MIN_TEMP_C, DYN_DEFAULT_MAX_TEMP_C, DYN_DEFAULT_TARGET_C,
            DYN_DEFAULT_MIN_SPEED, DYN_DEFAULT_MAX_SPEED,
            DYN_DEFAULT_EXPONENT, DYN_DEFAULT_HYSTERESIS, DYN_DEFAULT_RAMP_STEP
        };
        saveDynamic();
    }
}

void FanController::saveDynamic() {
    File f = LittleFS.open(DYN_CFG_PATH, "w");
    if (!f) return;
    JsonDocument doc;
    doc["minTempC"]    = _dyn.minTempC;
    doc["maxTempC"]    = _dyn.maxTempC;
    doc["targetC"]     = _dyn.targetC;
    doc["minSpeed"]    = _dyn.minSpeed;
    doc["maxSpeed"]    = _dyn.maxSpeed;
    doc["exponent"]    = _dyn.exponent;
    doc["hysteresisC"] = _dyn.hysteresisC;
    doc["rampStep"]    = _dyn.rampStep;
    serializeJson(doc, f);
    f.close();
}
