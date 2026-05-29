#pragma once

#include <Arduino.h>

// --- Firmware version ---
constexpr const char* FW_VERSION = "1.4.0";

// --- Pin Definitions ---
constexpr uint8_t PIN_FAN_PWM   = 4;
constexpr uint8_t PIN_FAN_TACH  = 5;
constexpr uint8_t PIN_DHT       = 6;
constexpr uint8_t PIN_I2C_SCL   = 7;
constexpr uint8_t PIN_I2C_SDA   = 8;
constexpr uint8_t PIN_ENCODER_CLK = 0;
constexpr uint8_t PIN_ENCODER_DT  = 1;
constexpr uint8_t PIN_ENCODER_SW  = 3;
constexpr uint8_t PIN_STATUS_LED  = 10;

// --- Status LED ---
constexpr bool     STATUS_LED_ACTIVE_HIGH       = true;
constexpr uint32_t STATUS_LED_PAIRING_BLINK_MS  = 250;
constexpr uint32_t STATUS_LED_CONNECTING_BLINK_MS = 1000;

// --- PWM Configuration ---
constexpr uint8_t  PWM_CHANNEL    = 0;
constexpr uint32_t PWM_FREQ       = 25000; // 25kHz per 4-pin fan spec
constexpr uint8_t  PWM_RESOLUTION = 8;     // 0-255

// --- Sensor Configuration ---
constexpr uint32_t SENSOR_READ_INTERVAL_MS = 2000;
constexpr uint8_t  SENSOR_AVERAGE_SAMPLES  = 5;

// --- Tachometer ---
constexpr uint32_t TACH_CALC_INTERVAL_MS = 1000;
constexpr uint8_t  TACH_PULSES_PER_REV   = 2; // most fans

// --- Fan Control Loop ---
constexpr uint32_t FAN_UPDATE_INTERVAL_MS = 250; // smooth ramp rate

// --- Dynamic Fan Control (default mode) ---
// Natural response curve: hold a quiet floor below the target band, then use a
// smoothstep ramp toward max speed. Exponent trims the ramp after smoothing:
// < 1 = earlier response, > 1 = quieter/later response.
constexpr float    DYN_DEFAULT_MIN_TEMP_C = 24.0f;  // low bound for curve preview/tuning
constexpr float    DYN_DEFAULT_MAX_TEMP_C = 45.0f;  // above: maxSpeed
constexpr float    DYN_DEFAULT_TARGET_C   = 30.0f;  // quiet-until target
constexpr uint8_t  DYN_DEFAULT_MIN_SPEED  = 20;     // quiet airflow floor
constexpr uint8_t  DYN_DEFAULT_MAX_SPEED  = 85;     // avoids default full blast
constexpr float    DYN_DEFAULT_EXPONENT   = 1.2f;   // natural, slightly quiet-biased ramp
constexpr float    DYN_DEFAULT_HYSTERESIS = 0.7f;   // °C — dead band above target
constexpr uint8_t  DYN_DEFAULT_RAMP_STEP  = 1;      // %/tick max change
constexpr uint8_t  FAN_KICKSTART_PCT      = 100;    // PWM during kickstart pulse
constexpr uint32_t FAN_KICKSTART_MS       = 700;    // duration of kickstart pulse

// --- OLED ---
constexpr uint8_t  OLED_I2C_ADDR    = 0x3C;
constexpr uint8_t  OLED_WIDTH       = 128;
constexpr uint8_t  OLED_HEIGHT      = 64;   // 0.96" SSD1306
constexpr uint32_t OLED_REFRESH_MS  = 500;

// --- Wi-Fi ---
constexpr const char* WIFI_AP_SSID     = "FanControl-Setup";
constexpr const char* WIFI_AP_PASSWORD = "fancontrol123";
constexpr const char* MDNS_HOSTNAME    = "fancontrol";
constexpr uint32_t    WIFI_CONNECT_TIMEOUT_MS = 15000;

// --- MQTT / Home Assistant ---
constexpr uint16_t MQTT_DEFAULT_PORT = 1883;
constexpr const char* MQTT_BASE_TOPIC = "fancontrol";
constexpr const char* HA_DISCOVERY_PREFIX = "homeassistant";
constexpr const char* HA_STATUS_TOPIC = "homeassistant/status";
constexpr uint32_t MQTT_PUBLISH_INTERVAL_MS = 5000;
constexpr uint32_t MQTT_RECONNECT_INTERVAL_MS = 10000;
constexpr uint8_t  MQTT_MAX_STR = 64;

// --- Presets ---
constexpr uint8_t MAX_CURVE_POINTS = 8;
constexpr uint8_t MAX_PRESETS      = 10;
constexpr uint8_t MAX_PRESET_NAME  = 32;

struct CurvePoint {
    float trigger;  // temperature (°C) or humidity (%)
    uint8_t speed;  // fan speed 0-100%
};

enum class ControlMode : uint8_t {
    DYNAMIC,         // continuous formula, default
    MANUAL,
    AUTO_TEMP,       // preset temp curve
    AUTO_HUMIDITY,   // preset humidity curve
    AUTO_COMBINED    // max(temp, humidity) preset curves
};

struct DynamicConfig {
    float   minTempC;
    float   maxTempC;
    float   targetC;
    uint8_t minSpeed;
    uint8_t maxSpeed;
    float   exponent;
    float   hysteresisC;
    uint8_t rampStep;
};

struct Preset {
    char name[MAX_PRESET_NAME];
    CurvePoint tempCurve[MAX_CURVE_POINTS];
    uint8_t tempCurveSize;
    CurvePoint humidityCurve[MAX_CURVE_POINTS];
    uint8_t humidityCurveSize;
    bool isDefault;
};

struct MqttConfig {
    char host[MQTT_MAX_STR];
    uint16_t port;
    char user[MQTT_MAX_STR];
    char pass[MQTT_MAX_STR];
    char clientId[MQTT_MAX_STR];
    bool enabled;
};
