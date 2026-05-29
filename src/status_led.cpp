#include "status_led.h"
#include "config.h"

void StatusLed::begin() {
    pinMode(PIN_STATUS_LED, OUTPUT);
    write(false);
    _lastToggle = millis();
}

void StatusLed::update(bool pairingMode, bool connected) {
    if (pairingMode) {
        uint32_t now = millis();
        if (now - _lastToggle >= STATUS_LED_PAIRING_BLINK_MS) {
            write(!_state);
            _lastToggle = now;
        }
        return;
    }

    if (connected) {
        write(true);
        return;
    }

    uint32_t now = millis();
    if (now - _lastToggle >= STATUS_LED_CONNECTING_BLINK_MS) {
        write(!_state);
        _lastToggle = now;
    }
}

void StatusLed::write(bool on) {
    _state = on;
    digitalWrite(PIN_STATUS_LED, on == STATUS_LED_ACTIVE_HIGH ? HIGH : LOW);
}
