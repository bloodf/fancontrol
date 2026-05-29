#pragma once

#include "config.h"

class FanController {
public:
    void begin();
    void update(float temperature, float humidity);

    void setMode(ControlMode mode) { _mode = mode; }
    ControlMode getMode() const { return _mode; }

    void setManualSpeed(uint8_t speed);
    uint8_t getManualSpeed() const { return _manualSpeed; }
    uint8_t getCurrentSpeed() const { return _currentSpeed; }
    uint8_t getTargetSpeed() const { return _targetSpeed; }
    uint16_t getRPM() const { return _rpm; }

    void setTempCurve(const CurvePoint* points, uint8_t count);
    void setHumidityCurve(const CurvePoint* points, uint8_t count);

    void setDynamicConfig(const DynamicConfig& cfg);
    DynamicConfig getDynamicConfig() const { return _dyn; }

private:
    ControlMode _mode = ControlMode::DYNAMIC;
    uint8_t _currentSpeed = 0;
    uint8_t _targetSpeed = 0;
    uint8_t _manualSpeed = 50;
    uint16_t _rpm = 0;
    uint32_t _lastTachCalc = 0;
    uint32_t _lastUpdate = 0;
    uint32_t _kickUntil = 0;       // kickstart end timestamp (ms)

    DynamicConfig _dyn = {
        DYN_DEFAULT_MIN_TEMP_C, DYN_DEFAULT_MAX_TEMP_C, DYN_DEFAULT_TARGET_C,
        DYN_DEFAULT_MIN_SPEED, DYN_DEFAULT_MAX_SPEED,
        DYN_DEFAULT_EXPONENT, DYN_DEFAULT_HYSTERESIS, DYN_DEFAULT_RAMP_STEP
    };

    CurvePoint _tempCurve[MAX_CURVE_POINTS] = {};
    uint8_t _tempCurveSize = 0;
    CurvePoint _humidityCurve[MAX_CURVE_POINTS] = {};
    uint8_t _humidityCurveSize = 0;

    void rampToward(uint8_t target);
    void applySpeed(uint8_t speed);
    uint8_t interpolateCurve(const CurvePoint* curve, uint8_t size, float value) const;
    uint8_t dynamicSpeed(float temperature);
    void calculateRPM();
    void loadDynamic();
    void saveDynamic();
};
