#include <Arduino.h>
#include "config.h"
#include "sensor_reader.h"
#include "fan_controller.h"
#include "preset_manager.h"
#include "wifi_manager.h"
#include "web_server.h"
#include "oled_display.h"
#include "mqtt_ha.h"
#include "status_led.h"
#include <WiFi.h>

static SensorReader sensor;
static FanController fan;
static PresetManager presets;
static WiFiManager wifiMgr;
static WebServer webServer;
static OledDisplay oled;
static MqttHA mqttHA;
static StatusLed statusLed;

enum class EncoderButtonEvent : uint8_t {
    NONE,
    SHORT_PRESS,
    LONG_PRESS,
};

enum class MenuItem : uint8_t {
    MANUAL,
    AUTO,
    DYNAMIC,
    WIFI,
};

static constexpr uint8_t MENU_COUNT = 4;
static constexpr uint32_t ENC_DEBOUNCE_MS = 30;
static constexpr uint32_t ENC_LONG_MS = 5000;
static constexpr uint32_t MENU_TIMEOUT_MS = 10000;

static uint8_t encLastState = 0;
static int8_t encAccum = 0;
static bool encSwLastRaw = HIGH;
static bool encSwStable = HIGH;
static uint32_t encSwLastChange = 0;
static uint32_t encSwPressStart = 0;
static bool encSwLongFired = false;
static bool menuOpen = false;
static uint8_t menuIndex = 0;
static uint32_t menuLastActivity = 0;

static uint8_t readEncoderState() {
    return ((digitalRead(PIN_ENCODER_CLK) == HIGH) ? 2 : 0) |
           ((digitalRead(PIN_ENCODER_DT)  == HIGH) ? 1 : 0);
}

static int8_t pollEncoderDelta() {
    static const int8_t TRANSITIONS[16] = {
         0, -1,  1,  0,
         1,  0,  0, -1,
        -1,  0,  0,  1,
         0,  1, -1,  0
    };

    uint8_t state = readEncoderState();
    if (state == encLastState) return 0;

    uint8_t idx = (encLastState << 2) | state;
    encLastState = state;
    encAccum += TRANSITIONS[idx];

    if (encAccum >= 4) {
        encAccum = 0;
        return 1;
    }
    if (encAccum <= -4) {
        encAccum = 0;
        return -1;
    }
    return 0;
}

static EncoderButtonEvent pollEncoderButton() {
    bool raw = digitalRead(PIN_ENCODER_SW);
    uint32_t now = millis();

    if (raw != encSwLastRaw) {
        encSwLastRaw = raw;
        encSwLastChange = now;
        return EncoderButtonEvent::NONE;
    }

    if (now - encSwLastChange >= ENC_DEBOUNCE_MS && raw != encSwStable) {
        encSwStable = raw;
        if (raw == LOW) {
            encSwPressStart = now;
            encSwLongFired = false;
        } else {
            uint32_t held = now - encSwPressStart;
            if (!encSwLongFired && held >= 50) {
                return EncoderButtonEvent::SHORT_PRESS;
            }
        }
    }

    if (encSwStable == LOW && !encSwLongFired && now - encSwPressStart >= ENC_LONG_MS) {
        encSwLongFired = true;
        return EncoderButtonEvent::LONG_PRESS;
    }

    return EncoderButtonEvent::NONE;
}

static uint8_t menuIndexForMode(ControlMode mode) {
    switch (mode) {
        case ControlMode::MANUAL: return (uint8_t)MenuItem::MANUAL;
        case ControlMode::DYNAMIC: return (uint8_t)MenuItem::DYNAMIC;
        case ControlMode::AUTO_TEMP:
        case ControlMode::AUTO_HUMIDITY:
        case ControlMode::AUTO_COMBINED:
            return (uint8_t)MenuItem::AUTO;
    }
    return (uint8_t)MenuItem::DYNAMIC;
}

static void openMenu() {
    if (oled.isHeld()) oled.clearHold();
    menuOpen = true;
    menuIndex = menuIndexForMode(fan.getMode());
    menuLastActivity = millis();
}

static void closeMenu() {
    menuOpen = false;
    menuLastActivity = 0;
}

static void showWifiInfo() {
    if (wifiMgr.isAPMode()) {
        char ssid[40], pass[40], ip[24];
        snprintf(ssid, sizeof(ssid), "SSID: %s", WIFI_AP_SSID);
        snprintf(pass, sizeof(pass), "PASS: %s", WIFI_AP_PASSWORD);
        snprintf(ip,   sizeof(ip),   "IP: %s", WiFi.softAPIP().toString().c_str());
        Serial.printf("[ENC] AP %s / %s / %s\n", ssid, pass, ip);
        oled.showInfoLandscape("AP MODE", ssid, pass, ip);
    } else if (wifiMgr.isConnected()) {
        char ssid[40], ip[40];
        snprintf(ssid, sizeof(ssid), "SSID: %s", WiFi.SSID().c_str());
        snprintf(ip,   sizeof(ip),   "IP: %s", WiFi.localIP().toString().c_str());
        Serial.printf("[ENC] STA %s / %s\n", ssid, ip);
        oled.showInfoLandscape("WIFI", ssid, ip);
    } else {
        oled.showInfoLandscape("WIFI", "offline", nullptr);
    }
}

static void resetWifi() {
    Serial.println("[ENC] long press -> forget WiFi, reboot to AP");
    oled.clearHold();
    oled.showMessage("Forgetting", "WiFi...");
    wifiMgr.clearCredentials();
    delay(500);
    ESP.restart();
}

static void applyActivePresetCurves() {
    const Preset* active = presets.getActivePreset();
    if (!active) return;
    fan.setTempCurve(active->tempCurve, active->tempCurveSize);
    fan.setHumidityCurve(active->humidityCurve, active->humidityCurveSize);
}

static void applyMenuSelection() {
    switch ((MenuItem)menuIndex) {
        case MenuItem::MANUAL:
            fan.setMode(ControlMode::MANUAL);
            Serial.println("[ENC] menu -> MANUAL");
            break;
        case MenuItem::AUTO:
            applyActivePresetCurves();
            fan.setMode(ControlMode::AUTO_TEMP);
            Serial.println("[ENC] menu -> AUTO preset temp");
            break;
        case MenuItem::DYNAMIC:
            fan.setMode(ControlMode::DYNAMIC);
            Serial.println("[ENC] menu -> DYNAMIC");
            break;
        case MenuItem::WIFI:
            showWifiInfo();
            break;
    }
    closeMenu();
}

static void handleEncoder() {
    int8_t delta = pollEncoderDelta();
    if (delta != 0) {
        if (oled.isHeld()) oled.clearHold();

        if (menuOpen) {
            int next = (int)menuIndex + delta;
            while (next < 0) next += MENU_COUNT;
            menuIndex = (uint8_t)(next % MENU_COUNT);
            menuLastActivity = millis();
        } else if (fan.getMode() == ControlMode::MANUAL) {
            int next = (int)fan.getManualSpeed() + delta;
            if (next < 0) next = 0;
            if (next > 100) next = 100;
            fan.setManualSpeed((uint8_t)next);
        } else {
            openMenu();
            int next = (int)menuIndex + delta;
            while (next < 0) next += MENU_COUNT;
            menuIndex = (uint8_t)(next % MENU_COUNT);
        }
    }

    EncoderButtonEvent press = pollEncoderButton();
    if (press == EncoderButtonEvent::SHORT_PRESS) {
        if (oled.isHeld()) {
            oled.clearHold();
        } else if (menuOpen) {
            applyMenuSelection();
        } else {
            openMenu();
        }
    } else if (press == EncoderButtonEvent::LONG_PRESS) {
        resetWifi();
    }

    if (menuOpen && millis() - menuLastActivity > MENU_TIMEOUT_MS) {
        closeMenu();
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.printf("\n=== FanControl v%s ===\n", FW_VERSION);
    Serial.println("Homelab Cabinet Controller");

    pinMode(PIN_ENCODER_CLK, INPUT_PULLUP);
    pinMode(PIN_ENCODER_DT, INPUT_PULLUP);
    pinMode(PIN_ENCODER_SW, INPUT_PULLUP);
    encLastState = readEncoderState();
    statusLed.begin();

    // Disable onboard LED (ESP32-C3 SuperMini: GPIO 8, active-low).
    // Drive HIGH before any other peripheral takes the pin.
#ifdef LED_BUILTIN
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);
#endif

    oled.begin();
    oled.showMessage("FanControl", "booting...");

    presets.begin();   // mounts LittleFS
    sensor.begin();
    fan.begin();       // load dynamic config from FS
    wifiMgr.begin();

    const Preset* active = presets.getActivePreset();
    if (active) {
        fan.setTempCurve(active->tempCurve, active->tempCurveSize);
        fan.setHumidityCurve(active->humidityCurve, active->humidityCurveSize);
        Serial.printf("Preset loaded: %s\n", active->name);
    }
    // Default mode: dynamic (continuous temp formula). Preset curves still available.
    fan.setMode(ControlMode::DYNAMIC);

    mqttHA.begin(fan, sensor, presets);
    webServer.begin(fan, sensor, presets, wifiMgr, mqttHA);

    Serial.printf("Ready @ http://%s\n", wifiMgr.getIP().c_str());
    oled.showMessage("Ready", wifiMgr.getIP().c_str());
}

void loop() {
    handleEncoder();
    sensor.update();
    fan.update(sensor.getTemperature(), sensor.getHumidity());
    wifiMgr.update();
    statusLed.update(wifiMgr.isAPMode(), wifiMgr.isConnected());
    mqttHA.update();
    webServer.update();
    oled.update(sensor.getTemperature(), sensor.getHumidity(),
                fan.getRPM(), fan.getCurrentSpeed(),
                fan.getTargetSpeed(), fan.getManualSpeed(), fan.getMode(),
                sensor.hasError(), wifiMgr.isConnected(),
                mqttHA.isConnected(), menuOpen, menuIndex,
                presets.getActivePresetName());
}
