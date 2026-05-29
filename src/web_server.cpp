#include "web_server.h"
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <Update.h>

static AsyncWebServer server(80);
static AsyncEventSource events("/api/events");

static const char* modeName(ControlMode m) {
    switch (m) {
        case ControlMode::DYNAMIC:       return "dynamic";
        case ControlMode::MANUAL:        return "manual";
        case ControlMode::AUTO_TEMP:
        case ControlMode::AUTO_HUMIDITY:
        case ControlMode::AUTO_COMBINED:
            return "auto";
    }
    return "dynamic";
}

void WebServer::begin(FanController& fan, SensorReader& sensor,
                      PresetManager& presets, WiFiManager& wifi,
                      MqttHA& mqtt) {
    _fan = &fan;
    _sensor = &sensor;
    _presets = &presets;
    _wifi = &wifi;
    _mqtt = &mqtt;

    setupRoutes();
    setupAPI();
    setupSSE();

    server.begin();
    Serial.println("Web server started");
}

void WebServer::update() {
    if (millis() - _lastSSE < 1000) return;
    _lastSSE = millis();
    events.send(buildStatusJSON().c_str(), "status", millis());
}

void WebServer::setupRoutes() {
    server.serveStatic("/", LittleFS, "/www/").setDefaultFile("index.html");
}

void WebServer::setupAPI() {
    server.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest* req) {
        req->send(200, "application/json", buildStatusJSON());
    });

    server.on("/api/speed", HTTP_POST, [](AsyncWebServerRequest* req) {},
        nullptr,
        [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            if (deserializeJson(doc, data, len)) {
                req->send(400, "application/json", "{\"error\":\"invalid json\"}");
                return;
            }
            uint8_t speed = doc["speed"] | 50;
            _fan->setManualSpeed(speed);
            _fan->setMode(ControlMode::MANUAL);
            req->send(200, "application/json", "{\"ok\":true}");
        });

    server.on("/api/mode", HTTP_POST, [](AsyncWebServerRequest* req) {},
        nullptr,
        [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            if (deserializeJson(doc, data, len)) {
                req->send(400, "application/json", "{\"error\":\"invalid json\"}");
                return;
            }
            String mode = doc["mode"] | "dynamic";
            if      (mode == "dynamic")       _fan->setMode(ControlMode::DYNAMIC);
            else if (mode == "manual")        _fan->setMode(ControlMode::MANUAL);
            else if (mode == "auto")          _fan->setMode(ControlMode::AUTO_TEMP);
            else if (mode == "auto_temp")     _fan->setMode(ControlMode::AUTO_TEMP);
            else if (mode == "auto_humidity") _fan->setMode(ControlMode::AUTO_HUMIDITY);
            else if (mode == "auto_combined") _fan->setMode(ControlMode::AUTO_COMBINED);
            req->send(200, "application/json", "{\"ok\":true}");
        });

    // --- Dynamic mode config ---
    server.on("/api/dynamic", HTTP_GET, [this](AsyncWebServerRequest* req) {
        auto d = _fan->getDynamicConfig();
        JsonDocument doc;
        doc["minTempC"]    = d.minTempC;
        doc["maxTempC"]    = d.maxTempC;
        doc["targetC"]     = d.targetC;
        doc["minSpeed"]    = d.minSpeed;
        doc["maxSpeed"]    = d.maxSpeed;
        doc["exponent"]    = d.exponent;
        doc["hysteresisC"] = d.hysteresisC;
        doc["rampStep"]    = d.rampStep;
        String out; serializeJson(doc, out);
        req->send(200, "application/json", out);
    });
    server.on("/api/dynamic", HTTP_POST, [](AsyncWebServerRequest* req) {},
        nullptr,
        [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            if (deserializeJson(doc, data, len)) {
                req->send(400, "application/json", "{\"error\":\"invalid json\"}");
                return;
            }
            DynamicConfig d = _fan->getDynamicConfig();
            d.minTempC    = doc["minTempC"]    | d.minTempC;
            d.maxTempC    = doc["maxTempC"]    | d.maxTempC;
            d.targetC     = doc["targetC"]     | d.targetC;
            d.minSpeed    = doc["minSpeed"]    | d.minSpeed;
            d.maxSpeed    = doc["maxSpeed"]    | d.maxSpeed;
            d.exponent    = doc["exponent"]    | d.exponent;
            d.hysteresisC = doc["hysteresisC"] | d.hysteresisC;
            d.rampStep    = doc["rampStep"]    | d.rampStep;
            _fan->setDynamicConfig(d);
            req->send(200, "application/json", "{\"ok\":true}");
        });

    server.on("/api/preset", HTTP_POST, [](AsyncWebServerRequest* req) {},
        nullptr,
        [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            if (deserializeJson(doc, data, len)) {
                req->send(400, "application/json", "{\"error\":\"invalid json\"}");
                return;
            }
            String name = doc["name"] | "";
            if (name.isEmpty()) {
                req->send(400, "application/json", "{\"error\":\"name required\"}");
                return;
            }
            _presets->setActivePreset(name.c_str());
            const Preset* p = _presets->getActivePreset();
            if (p) {
                _fan->setTempCurve(p->tempCurve, p->tempCurveSize);
                _fan->setHumidityCurve(p->humidityCurve, p->humidityCurveSize);
                _fan->setMode(ControlMode::AUTO_TEMP);
            }
            req->send(200, "application/json", "{\"ok\":true}");
        });

    server.on("/api/presets", HTTP_GET, [this](AsyncWebServerRequest* req) {
        JsonDocument doc;
        JsonArray arr = doc.to<JsonArray>();
        for (const auto& p : _presets->getPresets()) {
            JsonObject obj = arr.add<JsonObject>();
            obj["name"] = p.name;
            obj["isDefault"] = p.isDefault;

            JsonArray tc = obj["tempCurve"].to<JsonArray>();
            for (uint8_t i = 0; i < p.tempCurveSize; i++) {
                JsonObject pt = tc.add<JsonObject>();
                pt["trigger"] = p.tempCurve[i].trigger;
                pt["speed"] = p.tempCurve[i].speed;
            }

            JsonArray hc = obj["humidityCurve"].to<JsonArray>();
            for (uint8_t i = 0; i < p.humidityCurveSize; i++) {
                JsonObject pt = hc.add<JsonObject>();
                pt["trigger"] = p.humidityCurve[i].trigger;
                pt["speed"] = p.humidityCurve[i].speed;
            }
        }
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    server.on("/api/preset/save", HTTP_POST, [](AsyncWebServerRequest* req) {},
        nullptr,
        [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            if (deserializeJson(doc, data, len)) {
                req->send(400, "application/json", "{\"error\":\"invalid json\"}");
                return;
            }
            Preset p = {};
            strncpy(p.name, doc["name"] | "Custom", MAX_PRESET_NAME);
            p.isDefault = false;
            JsonArray tc = doc["tempCurve"].as<JsonArray>();
            for (JsonObject pt : tc) {
                if (p.tempCurveSize >= MAX_CURVE_POINTS) break;
                p.tempCurve[p.tempCurveSize] = { pt["trigger"].as<float>(), pt["speed"].as<uint8_t>() };
                p.tempCurveSize++;
            }
            JsonArray hc = doc["humidityCurve"].as<JsonArray>();
            for (JsonObject pt : hc) {
                if (p.humidityCurveSize >= MAX_CURVE_POINTS) break;
                p.humidityCurve[p.humidityCurveSize] = { pt["trigger"].as<float>(), pt["speed"].as<uint8_t>() };
                p.humidityCurveSize++;
            }
            if (_presets->getPreset(p.name)) _presets->updatePreset(p.name, p);
            else                              _presets->addPreset(p);
            req->send(200, "application/json", "{\"ok\":true}");
        });

    server.on("/api/preset/delete", HTTP_POST, [](AsyncWebServerRequest* req) {},
        nullptr,
        [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            if (deserializeJson(doc, data, len)) {
                req->send(400, "application/json", "{\"error\":\"invalid json\"}");
                return;
            }
            String name = doc["name"] | "";
            if (_presets->deletePreset(name.c_str())) {
                req->send(200, "application/json", "{\"ok\":true}");
            } else {
                req->send(400, "application/json", "{\"error\":\"cannot delete default preset\"}");
            }
        });

    server.on("/api/wifi", HTTP_POST, [](AsyncWebServerRequest* req) {},
        nullptr,
        [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            if (deserializeJson(doc, data, len)) {
                req->send(400, "application/json", "{\"error\":\"invalid json\"}");
                return;
            }
            String ssid = doc["ssid"] | "";
            String pass = doc["password"] | "";
            if (ssid.isEmpty()) {
                req->send(400, "application/json", "{\"error\":\"ssid required\"}");
                return;
            }
            req->send(200, "application/json", "{\"ok\":true,\"msg\":\"reconnecting...\"}");
            delay(500);
            _wifi->setCredentials(ssid.c_str(), pass.c_str());
        });

    server.on("/api/wifi/status", HTTP_GET, [this](AsyncWebServerRequest* req) {
        JsonDocument doc;
        doc["connected"] = _wifi->isConnected();
        doc["ap_mode"] = _wifi->isAPMode();
        doc["ip"] = _wifi->getIP();
        doc["hostname"] = MDNS_HOSTNAME;
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    // --- MQTT config ---
    server.on("/api/mqtt", HTTP_GET, [this](AsyncWebServerRequest* req) {
        JsonDocument doc;
        auto c = _mqtt->getConfig();
        doc["host"] = c.host;
        doc["port"] = c.port;
        doc["user"] = c.user;
        doc["clientId"] = c.clientId;
        doc["enabled"] = c.enabled;
        doc["connected"] = _mqtt->isConnected();
        String out; serializeJson(doc, out);
        req->send(200, "application/json", out);
    });
    server.on("/api/mqtt", HTTP_POST, [](AsyncWebServerRequest* req) {},
        nullptr,
        [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument doc;
            if (deserializeJson(doc, data, len)) {
                req->send(400, "application/json", "{\"error\":\"invalid json\"}");
                return;
            }
            MqttConfig cfg = _mqtt->getConfig();
            strlcpy(cfg.host, doc["host"] | cfg.host, MQTT_MAX_STR);
            cfg.port = doc["port"] | (cfg.port ? cfg.port : MQTT_DEFAULT_PORT);
            strlcpy(cfg.user, doc["user"] | cfg.user, MQTT_MAX_STR);
            if (doc["password"].is<const char*>()) {
                strlcpy(cfg.pass, doc["password"], MQTT_MAX_STR);
            }
            strlcpy(cfg.clientId, doc["clientId"] | cfg.clientId, MQTT_MAX_STR);
            cfg.enabled = doc["enabled"] | cfg.enabled;
            _mqtt->setConfig(cfg);
            req->send(200, "application/json", "{\"ok\":true}");
        });

    server.on("/api/ota", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            req->send(Update.hasError() ? 500 : 200, "application/json",
                Update.hasError() ? "{\"error\":\"update failed\"}" : "{\"ok\":true,\"msg\":\"rebooting...\"}");
            delay(500);
            ESP.restart();
        },
        [](AsyncWebServerRequest* req, const String& filename, size_t index, uint8_t* data, size_t len, bool final) {
            if (!index) {
                Serial.printf("OTA: %s\n", filename.c_str());
                Update.begin(UPDATE_SIZE_UNKNOWN);
            }
            Update.write(data, len);
            if (final) {
                Update.end(true);
                Serial.println("OTA complete");
            }
        });
}

void WebServer::setupSSE() {
    events.onConnect([](AsyncEventSourceClient* client) {
        client->send("{\"connected\":true}", "hello", millis());
    });
    server.addHandler(&events);
}

String WebServer::buildStatusJSON() {
    JsonDocument doc;
    doc["temperature"]   = round(_sensor->getTemperature() * 10.0f) / 10.0f;
    doc["humidity"]      = round(_sensor->getHumidity() * 10.0f) / 10.0f;
    doc["rpm"]           = _fan->getRPM();
    doc["speed"]         = _fan->getCurrentSpeed();
    doc["target_speed"]  = _fan->getTargetSpeed();
    doc["sensor_error"]  = _sensor->hasError();
    doc["active_preset"] = _presets->getActivePresetName();
    doc["mode"]          = modeName(_fan->getMode());

    auto d = _fan->getDynamicConfig();
    JsonObject dyn = doc["dynamic"].to<JsonObject>();
    dyn["minTempC"]    = d.minTempC;
    dyn["maxTempC"]    = d.maxTempC;
    dyn["targetC"]     = d.targetC;
    dyn["minSpeed"]    = d.minSpeed;
    dyn["maxSpeed"]    = d.maxSpeed;
    dyn["exponent"]    = d.exponent;
    dyn["hysteresisC"] = d.hysteresisC;
    dyn["rampStep"]    = d.rampStep;

    doc["mqtt_connected"] = _mqtt->isConnected();
    doc["mqtt_enabled"]   = _mqtt->getConfig().enabled;
    doc["ip"]             = _wifi->getIP();
    doc["ap_mode"]        = _wifi->isAPMode();
    doc["uptime"]         = millis() / 1000;
    doc["fw"]             = FW_VERSION;

    String out;
    serializeJson(doc, out);
    return out;
}
