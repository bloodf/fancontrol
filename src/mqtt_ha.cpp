#include "mqtt_ha.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <LittleFS.h>
#include <ArduinoJson.h>

static WiFiClient wifiClient;
static PubSubClient mqtt(wifiClient);
static MqttHA* g_self = nullptr;

static const char* MQTT_CFG_PATH = "/mqtt.json";

void MqttHA::begin(FanController& fan, SensorReader& sensor,
                   PresetManager& presets) {
    _fan = &fan; _sensor = &sensor; _presets = &presets;
    g_self = this;
    loadConfig();

    if (_cfg.clientId[0] == 0) {
        uint64_t mac = ESP.getEfuseMac();
        snprintf(_cfg.clientId, MQTT_MAX_STR, "fancontrol-%04X",
            (uint16_t)(mac & 0xFFFF));
    }

    mqtt.setBufferSize(4096);
    mqtt.setCallback([](char* topic, uint8_t* payload, unsigned int len) {
        if (g_self) g_self->onMessage(topic, payload, len);
    });
}

bool MqttHA::isConnected() const {
    return mqtt.connected();
}

void MqttHA::setConfig(const MqttConfig& cfg) {
    _cfg = cfg;
    saveConfig();
    if (mqtt.connected()) mqtt.disconnect();
    _discoveryPublished = false;
    _lastReconnect = 0;
}

void MqttHA::update() {
    if (!_cfg.enabled || _cfg.host[0] == 0) return;
    if (WiFi.status() != WL_CONNECTED) return;

    if (!mqtt.connected()) {
        if (millis() - _lastReconnect < MQTT_RECONNECT_INTERVAL_MS && _lastReconnect != 0) return;
        _lastReconnect = millis();
        mqtt.setServer(_cfg.host, _cfg.port ? _cfg.port : MQTT_DEFAULT_PORT);
        connect();
        return;
    }

    mqtt.loop();

    if (!_discoveryPublished) {
        publishDiscovery();
        _discoveryPublished = true;
        publishState();
        _lastPublish = millis();
    }

    if (millis() - _lastPublish > MQTT_PUBLISH_INTERVAL_MS) {
        _lastPublish = millis();
        publishState();
    }
}

String MqttHA::stateTopic() const {
    return String(MQTT_BASE_TOPIC) + "/" + _cfg.clientId + "/state";
}
String MqttHA::availTopic() const {
    return String(MQTT_BASE_TOPIC) + "/" + _cfg.clientId + "/available";
}
String MqttHA::cmdTopic(const char* what) const {
    return String(MQTT_BASE_TOPIC) + "/" + _cfg.clientId + "/cmd/" + what;
}

void MqttHA::connect() {
    Serial.printf("MQTT connecting to %s:%u as %s\n",
        _cfg.host, _cfg.port ? _cfg.port : MQTT_DEFAULT_PORT, _cfg.clientId);

    String avail = availTopic();
    const char* user = _cfg.user[0] ? _cfg.user : nullptr;
    const char* pass = _cfg.pass[0] ? _cfg.pass : nullptr;

    bool ok = mqtt.connect(_cfg.clientId, user, pass,
        avail.c_str(), 0, true, "offline");
    if (!ok) {
        Serial.printf("MQTT connect failed, rc=%d\n", mqtt.state());
        return;
    }
    Serial.println("MQTT connected");
    mqtt.publish(avail.c_str(), "online", true);
    mqtt.subscribe(cmdTopic("fan_power").c_str());
    mqtt.subscribe(cmdTopic("speed").c_str());
    mqtt.subscribe(cmdTopic("mode").c_str());
    mqtt.subscribe(cmdTopic("preset").c_str());
    mqtt.subscribe(cmdTopic("target").c_str());
    mqtt.subscribe(cmdTopic("dyn_min_temp").c_str());
    mqtt.subscribe(cmdTopic("dyn_max_temp").c_str());
    mqtt.subscribe(cmdTopic("dyn_min_speed").c_str());
    mqtt.subscribe(cmdTopic("dyn_max_speed").c_str());
    mqtt.subscribe(cmdTopic("dyn_exponent").c_str());
    mqtt.subscribe(cmdTopic("dyn_hysteresis").c_str());
    mqtt.subscribe(cmdTopic("dyn_ramp").c_str());
    mqtt.subscribe(cmdTopic("restart").c_str());
    mqtt.subscribe(HA_STATUS_TOPIC);
    _discoveryPublished = false;
}

static void addDeviceBlock(JsonDocument& doc, const char* clientId) {
    JsonObject dev = doc["device"].to<JsonObject>();
    JsonArray ids = dev["ids"].to<JsonArray>();
    ids.add(clientId);
    dev["name"] = "FanControl";
    dev["mf"] = "DIY";
    dev["mdl"] = "ESP32-C3 Fan Controller";
    dev["sw"] = FW_VERSION;
}

void MqttHA::publishDiscovery() {
    String state = stateTopic();
    String avail = availTopic();
    String base = String(HA_DISCOVERY_PREFIX) + "/";

    auto pub = [&](const char* component, const char* suffix, JsonDocument& doc) {
        addDeviceBlock(doc, _cfg.clientId);
        String t = base + component + "/" + _cfg.clientId + "_" + suffix + "/config";
        String out; serializeJson(doc, out);
        mqtt.publish(t.c_str(), out.c_str(), true);
    };

    auto numEntity = [&](const char* name, const char* suffix, const char* cmd,
                         const char* valTpl, float mn, float mx, float step,
                         const char* unit, const char* devCla, bool diag) {
        JsonDocument d;
        d["name"]=name; d["uniq_id"]=String(_cfg.clientId)+"_"+suffix;
        d["stat_t"]=state; d["avty_t"]=avail; d["cmd_t"]=cmdTopic(cmd);
        d["val_tpl"]=valTpl;
        d["min"]=mn; d["max"]=mx; d["step"]=step;
        if (unit && unit[0]) d["unit_of_meas"]=unit;
        if (devCla && devCla[0]) d["dev_cla"]=devCla;
        if (diag) d["ent_cat"]="config";
        d["mode"]="box";
        pub("number",suffix,d);
    };
    auto sensor = [&](const char* name, const char* suffix, const char* tpl,
                      const char* unit, const char* devCla, const char* stCla,
                      bool diag) {
        JsonDocument d;
        d["name"]=name; d["uniq_id"]=String(_cfg.clientId)+"_"+suffix;
        d["stat_t"]=state; d["avty_t"]=avail;
        d["val_tpl"]=tpl;
        if (unit && unit[0])  d["unit_of_meas"]=unit;
        if (devCla && devCla[0]) d["dev_cla"]=devCla;
        if (stCla  && stCla[0])  d["stat_cla"]=stCla;
        if (diag) d["ent_cat"]="diagnostic";
        pub("sensor",suffix,d);
    };

    // --- Primary sensors ---
    sensor("Cabinet Temperature","temp","{{ value_json.temperature }}","°C","temperature","measurement",false);
    sensor("Cabinet Humidity","hum","{{ value_json.humidity }}","%","humidity","measurement",false);
    sensor("Fan RPM","rpm","{{ value_json.rpm }}","rpm",nullptr,"measurement",false);
    sensor("Fan Target Speed","tspeed","{{ value_json.target_speed }}","%",nullptr,"measurement",true);

    // --- Diagnostics ---
    sensor("WiFi Signal","rssi","{{ value_json.rssi }}","dBm","signal_strength","measurement",true);
    sensor("Uptime","uptime","{{ value_json.uptime }}","s","duration","total_increasing",true);
    sensor("IP Address","ip","{{ value_json.ip }}",nullptr,nullptr,nullptr,true);
    sensor("Firmware","fw","{{ value_json.fw }}",nullptr,nullptr,nullptr,true);

    // --- Fault binary sensor ---
    { JsonDocument d;
      d["name"]="Sensor Fault"; d["uniq_id"]=String(_cfg.clientId)+"_fault";
      d["stat_t"]=state; d["avty_t"]=avail;
      d["val_tpl"]="{{ 'ON' if value_json.sensor_error else 'OFF' }}";
      d["dev_cla"]="problem"; d["ent_cat"]="diagnostic";
      pub("binary_sensor","fault",d); }

    // --- Native fan entity + detailed controls ---
    { JsonDocument d;
      d["name"]="Fan"; d["uniq_id"]=String(_cfg.clientId)+"_fan";
      d["state_topic"]=state; d["availability_topic"]=avail;
      d["command_topic"]=cmdTopic("fan_power");
      d["state_value_template"]="{{ value_json.fan_state }}";
      d["payload_on"]="ON"; d["payload_off"]="OFF";
      d["percentage_state_topic"]=state;
      d["percentage_command_topic"]=cmdTopic("speed");
      d["percentage_value_template"]="{{ value_json.speed }}";
      d["speed_range_min"]=1; d["speed_range_max"]=100;
      d["preset_mode_state_topic"]=state;
      d["preset_mode_command_topic"]=cmdTopic("mode");
      d["preset_mode_value_template"]="{{ value_json.mode }}";
      JsonArray modes=d["preset_modes"].to<JsonArray>();
      modes.add("dynamic"); modes.add("manual"); modes.add("auto");
      pub("fan","fan",d); }
    { JsonDocument d;
      d["name"]="Fan Speed"; d["uniq_id"]=String(_cfg.clientId)+"_speed";
      d["stat_t"]=state; d["avty_t"]=avail; d["cmd_t"]=cmdTopic("speed");
      d["val_tpl"]="{{ value_json.speed }}";
      d["min"]=0; d["max"]=100; d["step"]=1; d["unit_of_meas"]="%"; d["mode"]="slider";
      pub("number","speed",d); }
    { JsonDocument d;
      d["name"]="Fan Mode"; d["uniq_id"]=String(_cfg.clientId)+"_mode";
      d["stat_t"]=state; d["avty_t"]=avail; d["cmd_t"]=cmdTopic("mode");
      d["val_tpl"]="{{ value_json.mode }}";
      JsonArray o=d["options"].to<JsonArray>();
      o.add("dynamic"); o.add("manual"); o.add("auto");
      pub("select","mode",d); }
    { JsonDocument d;
      d["name"]="Fan Preset"; d["uniq_id"]=String(_cfg.clientId)+"_preset";
      d["stat_t"]=state; d["avty_t"]=avail; d["cmd_t"]=cmdTopic("preset");
      d["val_tpl"]="{{ value_json.preset }}";
      JsonArray o=d["options"].to<JsonArray>();
      for (const auto& p : _presets->getPresets()) o.add(p.name);
      pub("select","preset",d); }

    // --- Dynamic config (all params) ---
    numEntity("Dynamic Target","target","target","{{ value_json.dyn_target }}",15,70,0.5,"°C","temperature",false);
    numEntity("Dynamic Min Temp","dyn_min_temp","dyn_min_temp","{{ value_json.dyn_min }}",0,80,0.5,"°C","temperature",true);
    numEntity("Dynamic Max Temp","dyn_max_temp","dyn_max_temp","{{ value_json.dyn_max }}",10,100,0.5,"°C","temperature",true);
    numEntity("Dynamic Min Speed","dyn_min_speed","dyn_min_speed","{{ value_json.dyn_min_speed }}",0,100,1,"%",nullptr,true);
    numEntity("Dynamic Max Speed","dyn_max_speed","dyn_max_speed","{{ value_json.dyn_max_speed }}",0,100,1,"%",nullptr,true);
    numEntity("Dynamic Exponent","dyn_exponent","dyn_exponent","{{ value_json.dyn_exp }}",0.2,5.0,0.1,nullptr,nullptr,true);
    numEntity("Dynamic Hysteresis","dyn_hysteresis","dyn_hysteresis","{{ value_json.dyn_hyst }}",0,5,0.1,"°C",nullptr,true);
    numEntity("Dynamic Ramp Step","dyn_ramp","dyn_ramp","{{ value_json.dyn_ramp }}",1,50,1,"%",nullptr,true);

    // --- Restart button ---
    { JsonDocument d;
      d["name"]="Restart"; d["uniq_id"]=String(_cfg.clientId)+"_restart";
      d["avty_t"]=avail; d["cmd_t"]=cmdTopic("restart");
      d["payload_press"]="restart"; d["dev_cla"]="restart"; d["ent_cat"]="config";
      pub("button","restart",d); }

    Serial.println("MQTT HA discovery published");
}

void MqttHA::publishState() {
    JsonDocument doc;
    doc["temperature"] = round(_sensor->getTemperature() * 10.0f) / 10.0f;
    doc["humidity"]    = round(_sensor->getHumidity() * 10.0f) / 10.0f;
    doc["rpm"]         = _fan->getRPM();
    doc["speed"]       = _fan->getCurrentSpeed();
    doc["fan_state"]   = _fan->getCurrentSpeed() > 0 ? "ON" : "OFF";
    doc["target_speed"]= _fan->getTargetSpeed();
    doc["preset"]      = _presets->getActivePresetName();
    doc["sensor_error"]= _sensor->hasError();
    doc["rssi"]        = WiFi.RSSI();
    doc["uptime"]      = (uint32_t)(millis()/1000);
    doc["ip"]          = WiFi.localIP().toString();
    doc["fw"]          = FW_VERSION;

    auto dyn = _fan->getDynamicConfig();
    doc["dyn_target"]    = dyn.targetC;
    doc["dyn_min"]       = dyn.minTempC;
    doc["dyn_max"]       = dyn.maxTempC;
    doc["dyn_min_speed"] = dyn.minSpeed;
    doc["dyn_max_speed"] = dyn.maxSpeed;
    doc["dyn_exp"]       = dyn.exponent;
    doc["dyn_hyst"]      = dyn.hysteresisC;
    doc["dyn_ramp"]      = dyn.rampStep;

    const char* m = "dynamic";
    switch (_fan->getMode()) {
        case ControlMode::DYNAMIC:       m="dynamic"; break;
        case ControlMode::MANUAL:        m="manual"; break;
        case ControlMode::AUTO_TEMP:
        case ControlMode::AUTO_HUMIDITY:
        case ControlMode::AUTO_COMBINED:
            m="auto"; break;
    }
    doc["mode"] = m;
    String out; serializeJson(doc, out);
    mqtt.publish(stateTopic().c_str(), out.c_str(), true);
}

void MqttHA::onMessage(const char* topic, const uint8_t* payload, unsigned int len) {
    String t(topic);
    String body;
    body.reserve(len);
    for (unsigned int i = 0; i < len; i++) body += (char)payload[i];
    body.trim();

    if (t == HA_STATUS_TOPIC) {
        if (body == "online") {
            Serial.println("Home Assistant online, refreshing MQTT discovery");
            _discoveryPublished = false;
        }
        return;
    }

    if (t.endsWith("/cmd/fan_power")) {
        if (body == "OFF" || body == "off" || body == "0") {
            _fan->setManualSpeed(0);
            _fan->setMode(ControlMode::MANUAL);
        } else if (body == "ON" || body == "on" || body == "1") {
            if (_fan->getManualSpeed() == 0) _fan->setManualSpeed(50);
            _fan->setMode(ControlMode::MANUAL);
        }
    } else if (t.endsWith("/cmd/speed")) {
        int v = body.toInt();
        if (v < 0) v = 0; if (v > 100) v = 100;
        _fan->setManualSpeed((uint8_t)v);
        _fan->setMode(ControlMode::MANUAL);
    } else if (t.endsWith("/cmd/mode")) {
        if      (body == "dynamic")       _fan->setMode(ControlMode::DYNAMIC);
        else if (body == "manual")        _fan->setMode(ControlMode::MANUAL);
        else if (body == "auto")          _fan->setMode(ControlMode::AUTO_TEMP);
        else if (body == "auto_temp")     _fan->setMode(ControlMode::AUTO_TEMP);
        else if (body == "auto_humidity") _fan->setMode(ControlMode::AUTO_HUMIDITY);
        else if (body == "auto_combined") _fan->setMode(ControlMode::AUTO_COMBINED);
    } else if (t.endsWith("/cmd/preset")) {
        _presets->setActivePreset(body.c_str());
        const Preset* p = _presets->getActivePreset();
        if (p) {
            _fan->setTempCurve(p->tempCurve, p->tempCurveSize);
            _fan->setHumidityCurve(p->humidityCurve, p->humidityCurveSize);
            _fan->setMode(ControlMode::AUTO_TEMP);
        }
    } else if (t.endsWith("/cmd/target")) {
        DynamicConfig d = _fan->getDynamicConfig(); d.targetC = body.toFloat(); _fan->setDynamicConfig(d);
    } else if (t.endsWith("/cmd/dyn_min_temp")) {
        DynamicConfig d = _fan->getDynamicConfig(); d.minTempC = body.toFloat(); _fan->setDynamicConfig(d);
    } else if (t.endsWith("/cmd/dyn_max_temp")) {
        DynamicConfig d = _fan->getDynamicConfig(); d.maxTempC = body.toFloat(); _fan->setDynamicConfig(d);
    } else if (t.endsWith("/cmd/dyn_min_speed")) {
        DynamicConfig d = _fan->getDynamicConfig(); d.minSpeed = (uint8_t)body.toInt(); _fan->setDynamicConfig(d);
    } else if (t.endsWith("/cmd/dyn_max_speed")) {
        DynamicConfig d = _fan->getDynamicConfig(); d.maxSpeed = (uint8_t)body.toInt(); _fan->setDynamicConfig(d);
    } else if (t.endsWith("/cmd/dyn_exponent")) {
        DynamicConfig d = _fan->getDynamicConfig(); d.exponent = body.toFloat(); _fan->setDynamicConfig(d);
    } else if (t.endsWith("/cmd/dyn_hysteresis")) {
        DynamicConfig d = _fan->getDynamicConfig(); d.hysteresisC = body.toFloat(); _fan->setDynamicConfig(d);
    } else if (t.endsWith("/cmd/dyn_ramp")) {
        DynamicConfig d = _fan->getDynamicConfig(); d.rampStep = (uint8_t)body.toInt(); _fan->setDynamicConfig(d);
    } else if (t.endsWith("/cmd/restart")) {
        Serial.println("Restart requested via MQTT");
        delay(200);
        ESP.restart();
    }
    publishState();
}

void MqttHA::loadConfig() {
    if (!LittleFS.exists(MQTT_CFG_PATH)) return;
    File f = LittleFS.open(MQTT_CFG_PATH, "r");
    if (!f) return;
    JsonDocument doc;
    if (!deserializeJson(doc, f)) {
        strlcpy(_cfg.host, doc["host"] | "", MQTT_MAX_STR);
        _cfg.port = doc["port"] | MQTT_DEFAULT_PORT;
        strlcpy(_cfg.user, doc["user"] | "", MQTT_MAX_STR);
        strlcpy(_cfg.pass, doc["pass"] | "", MQTT_MAX_STR);
        strlcpy(_cfg.clientId, doc["clientId"] | "", MQTT_MAX_STR);
        _cfg.enabled = doc["enabled"] | false;
    }
    f.close();
}

void MqttHA::saveConfig() {
    File f = LittleFS.open(MQTT_CFG_PATH, "w");
    if (!f) return;
    JsonDocument doc;
    doc["host"] = _cfg.host;
    doc["port"] = _cfg.port;
    doc["user"] = _cfg.user;
    doc["pass"] = _cfg.pass;
    doc["clientId"] = _cfg.clientId;
    doc["enabled"] = _cfg.enabled;
    serializeJson(doc, f);
    f.close();
}
