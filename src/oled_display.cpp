#include "oled_display.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Display mounted landscape: native 128x64.
static Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
static constexpr uint8_t DISP_W = 128;
static constexpr uint8_t DISP_H = 64;

static const char* modeLabel(ControlMode mode) {
    switch (mode) {
        case ControlMode::MANUAL: return "MANUAL";
        case ControlMode::DYNAMIC: return "DYNAMIC";
        case ControlMode::AUTO_TEMP:
        case ControlMode::AUTO_HUMIDITY:
        case ControlMode::AUTO_COMBINED:
            return "AUTO";
    }
    return "DYNAMIC";
}

static const char* menuLabel(uint8_t idx) {
    switch (idx) {
        case 0: return "Manual";
        case 1: return "Auto";
        case 2: return "Dynamic";
        case 3: return "WiFi";
    }
    return "";
}

bool OledDisplay::begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(400000);
    if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
        Serial.println("OLED init failed");
        _ready = false;
        return false;
    }
    _ready = true;
    oled.setRotation(0); // landscape 128x64. Use 2 if upside-down.
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.println("FanControl");
    oled.println("boot...");
    oled.display();
    return true;
}

void OledDisplay::showMessage(const char* line1, const char* line2) {
    if (!_ready) return;
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.println(line1);
    if (line2) {
        oled.setCursor(0, 12);
        oled.println(line2);
    }
    oled.display();
}

void OledDisplay::showInfoLandscape(const char* title, const char* line1,
                                     const char* line2, const char* line3) {
    if (!_ready) return;
    _hold = true;
    oled.setRotation(0); // landscape 128x64
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.print(title);
    oled.drawFastHLine(0, 9, 128, SSD1306_WHITE);
    if (line1) { oled.setCursor(0, 12); oled.print(line1); }
    if (line2) { oled.setCursor(0, 22); oled.print(line2); }
    if (line3) { oled.setCursor(0, 32); oled.print(line3); }
    oled.display();
}

void OledDisplay::clearHold() {
    if (!_ready) return;
    _hold = false;
    oled.setRotation(0); // back to landscape
    oled.clearDisplay();
    oled.display();
    _lastDraw = 0; // force redraw next tick
}

void OledDisplay::update(float temperature, float humidity, uint16_t rpm,
                         uint8_t speedPct, uint8_t targetPct, uint8_t manualPct,
                         ControlMode mode, bool sensorError, bool wifiConnected,
                         bool mqttConnected, bool menuOpen, uint8_t menuIndex,
                         const char* activePreset) {
    if (!_ready) return;
    if (_hold) return;
    if (millis() - _lastDraw < OLED_REFRESH_MS) return;
    _lastDraw = millis();

    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);

    if (menuOpen) {
        oled.setCursor(0, 0);
        oled.print("MENU");
        oled.drawFastHLine(0, 9, DISP_W, SSD1306_WHITE);
        for (uint8_t i = 0; i < 4; i++) {
            uint8_t y = 14 + i * 12;
            if (i == menuIndex) {
                oled.fillRect(0, y - 2, DISP_W, 10, SSD1306_WHITE);
                oled.setTextColor(SSD1306_BLACK);
            } else {
                oled.setTextColor(SSD1306_WHITE);
            }
            oled.setCursor(4, y);
            oled.print(menuLabel(i));
        }
        oled.setTextColor(SSD1306_WHITE);
        oled.display();
        return;
    }

    char line[24];
    if (sensorError) {
        snprintf(line, sizeof(line), "Temp --C  Hum --%%");
    } else {
        int t = (int)(temperature + 0.5f);
        if (t > 99) t = 99;
        if (t < -9) t = -9;
        int h = (int)(humidity + 0.5f);
        if (h > 99) h = 99;
        if (h < 0) h = 0;
        snprintf(line, sizeof(line), "Temp %2dC  Hum %2d%%", t, h);
    }
    oled.setCursor(0, 0);
    oled.print(line);

    snprintf(line, sizeof(line), "Fan %3u%%  Tgt %3u%%", speedPct, targetPct);
    oled.setCursor(0, 11);
    oled.print(line);

    snprintf(line, sizeof(line), "RPM %4u", rpm);
    oled.setCursor(0, 22);
    oled.print(line);

    snprintf(line, sizeof(line), "%s", modeLabel(mode));
    oled.setCursor(0, 33);
    oled.print(line);
    if (mode == ControlMode::MANUAL) {
        snprintf(line, sizeof(line), "Set %3u%%", manualPct);
    } else if (mode == ControlMode::DYNAMIC) {
        snprintf(line, sizeof(line), "Curve");
    } else {
        snprintf(line, sizeof(line), "%s", activePreset ? activePreset : "Preset");
    }
    oled.setCursor(64, 33);
    oled.print(line);

    snprintf(line, sizeof(line), "WiFi:%s MQTT:%s",
             wifiConnected ? "OK" : "--",
             mqttConnected ? "OK" : "--");
    oled.setCursor(0, 54);
    oled.print(line);

    if (wifiConnected) {
        oled.drawPixel(DISP_W - 3, 2, SSD1306_WHITE);
        oled.drawPixel(DISP_W - 2, 1, SSD1306_WHITE);
        oled.drawPixel(DISP_W - 1, 0, SSD1306_WHITE);
    }
    oled.drawFastHLine(0, DISP_H - 12, DISP_W, SSD1306_WHITE);

    oled.display();
}
