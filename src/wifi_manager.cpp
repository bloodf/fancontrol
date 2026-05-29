#include "wifi_manager.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <LittleFS.h>

static const char* WIFI_FILE = "/wifi.json";

void WiFiManager::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    loadCredentials();
}

void WiFiManager::update() {
    if (millis() - _lastCheck < 5000) return;
    _lastCheck = millis();

    if (_apMode) return;

    _connected = WiFi.status() == WL_CONNECTED;

    if (!_connected && millis() > WIFI_CONNECT_TIMEOUT_MS) {
        if (WiFi.SSID().isEmpty()) {
            startAP();
        }
    }
}

void WiFiManager::loadCredentials() {
    String ssid, pass;

    if (LittleFS.exists(WIFI_FILE)) {
        File f = LittleFS.open(WIFI_FILE, "r");
        if (f) {
            ssid = f.readStringUntil('\n');
            pass = f.readStringUntil('\n');
            f.close();
            ssid.trim();
            pass.trim();
        }
    }

#ifdef WIFI_DEFAULT_SSID
    if (ssid.isEmpty()) {
        ssid = WIFI_DEFAULT_SSID;
        #ifdef WIFI_DEFAULT_PASS
            pass = WIFI_DEFAULT_PASS;
        #endif
        Serial.println("Using compiled-in WiFi credentials");
    }
#endif

    if (ssid.isEmpty()) {
        startAP();
        return;
    }

    WiFi.begin(ssid.c_str(), pass.c_str());
    Serial.printf("Connecting to %s...\n", ssid.c_str());

    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
        delay(250);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        _connected = true;
        Serial.printf("\nConnected: %s\n", WiFi.localIP().toString().c_str());
        MDNS.begin(MDNS_HOSTNAME);
        if (!LittleFS.exists(WIFI_FILE)) {
            File f = LittleFS.open(WIFI_FILE, "w");
            if (f) { f.println(ssid); f.println(pass); f.close(); }
        }
    } else {
        Serial.println("\nSTA failed, starting AP");
        startAP();
    }
}

void WiFiManager::saveCredentials() {
    File f = LittleFS.open(WIFI_FILE, "w");
    if (f) {
        f.println(WiFi.SSID());
        f.println(WiFi.psk());
        f.close();
    }
}

void WiFiManager::startAP() {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASSWORD);
    _apMode = true;
    Serial.printf("AP mode: %s @ %s\n", WIFI_AP_SSID, WiFi.softAPIP().toString().c_str());
    MDNS.begin(MDNS_HOSTNAME);
}

void WiFiManager::connectSTA() {
    _apMode = false;
    WiFi.mode(WIFI_STA);
    loadCredentials();
}

void WiFiManager::setCredentials(const char* ssid, const char* password) {
    File f = LittleFS.open(WIFI_FILE, "w");
    if (f) {
        f.println(ssid);
        f.println(password);
        f.close();
    }

    WiFi.begin(ssid, password);
    Serial.printf("Connecting to %s...\n", ssid);

    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
        delay(250);
    }

    if (WiFi.status() == WL_CONNECTED) {
        _connected = true;
        _apMode = false;
        Serial.printf("Connected: %s\n", WiFi.localIP().toString().c_str());
    }
}

void WiFiManager::clearCredentials() {
    LittleFS.remove(WIFI_FILE);
}

String WiFiManager::getIP() const {
    if (_apMode) return WiFi.softAPIP().toString();
    return WiFi.localIP().toString();
}
