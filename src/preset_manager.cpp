#include "preset_manager.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

static const char* PRESETS_FILE = "/presets.json";
static const char* ACTIVE_FILE = "/active_preset.txt";

void PresetManager::begin() {
    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS mount failed");
        return;
    }

    if (LittleFS.exists(PRESETS_FILE)) {
        loadPresets();
    } else {
        initDefaults();
        savePresets();
    }

    if (LittleFS.exists(ACTIVE_FILE)) {
        File f = LittleFS.open(ACTIVE_FILE, "r");
        if (f) {
            String name = f.readString();
            name.trim();
            strncpy(_activePresetName, name.c_str(), MAX_PRESET_NAME - 1);
            f.close();
        }
    }
}

void PresetManager::initDefaults() {
    _presets.clear();

    // Silent — nighttime, minimal noise
    Preset silent = {};
    strncpy(silent.name, "Silent", MAX_PRESET_NAME);
    silent.isDefault = true;
    silent.tempCurve[0] = {25.0f, 10};
    silent.tempCurve[1] = {30.0f, 20};
    silent.tempCurve[2] = {35.0f, 30};
    silent.tempCurve[3] = {40.0f, 40};
    silent.tempCurve[4] = {50.0f, 60};
    silent.tempCurveSize = 5;
    silent.humidityCurve[0] = {50.0f, 0};
    silent.humidityCurve[1] = {70.0f, 20};
    silent.humidityCurve[2] = {85.0f, 40};
    silent.humidityCurveSize = 3;
    _presets.push_back(silent);

    // Balanced — daily homelab operation
    Preset balanced = {};
    strncpy(balanced.name, "Balanced", MAX_PRESET_NAME);
    balanced.isDefault = true;
    balanced.tempCurve[0] = {25.0f, 15};
    balanced.tempCurve[1] = {30.0f, 30};
    balanced.tempCurve[2] = {35.0f, 50};
    balanced.tempCurve[3] = {40.0f, 70};
    balanced.tempCurve[4] = {45.0f, 90};
    balanced.tempCurve[5] = {50.0f, 100};
    balanced.tempCurveSize = 6;
    balanced.humidityCurve[0] = {50.0f, 0};
    balanced.humidityCurve[1] = {65.0f, 30};
    balanced.humidityCurve[2] = {75.0f, 60};
    balanced.humidityCurve[3] = {85.0f, 100};
    balanced.humidityCurveSize = 4;
    _presets.push_back(balanced);

    // Performance — heavy workloads, VMs, transcoding
    Preset performance = {};
    strncpy(performance.name, "Performance", MAX_PRESET_NAME);
    performance.isDefault = true;
    performance.tempCurve[0] = {25.0f, 30};
    performance.tempCurve[1] = {30.0f, 50};
    performance.tempCurve[2] = {35.0f, 70};
    performance.tempCurve[3] = {40.0f, 90};
    performance.tempCurve[4] = {45.0f, 100};
    performance.tempCurveSize = 5;
    performance.humidityCurve[0] = {45.0f, 10};
    performance.humidityCurve[1] = {60.0f, 40};
    performance.humidityCurve[2] = {70.0f, 70};
    performance.humidityCurve[3] = {80.0f, 100};
    performance.humidityCurveSize = 4;
    _presets.push_back(performance);

    // Critical — overheat protection
    Preset critical = {};
    strncpy(critical.name, "Critical", MAX_PRESET_NAME);
    critical.isDefault = true;
    critical.tempCurve[0] = {30.0f, 40};
    critical.tempCurve[1] = {35.0f, 60};
    critical.tempCurve[2] = {40.0f, 80};
    critical.tempCurve[3] = {45.0f, 100};
    critical.tempCurveSize = 4;
    critical.humidityCurve[0] = {40.0f, 20};
    critical.humidityCurve[1] = {60.0f, 50};
    critical.humidityCurve[2] = {70.0f, 80};
    critical.humidityCurve[3] = {80.0f, 100};
    critical.humidityCurveSize = 4;
    _presets.push_back(critical);
}

void PresetManager::loadPresets() {
    File f = LittleFS.open(PRESETS_FILE, "r");
    if (!f) return;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) {
        Serial.printf("Preset parse error: %s\n", err.c_str());
        initDefaults();
        return;
    }

    _presets.clear();
    JsonArray arr = doc["presets"].as<JsonArray>();
    for (JsonObject obj : arr) {
        Preset p = {};
        strncpy(p.name, obj["name"] | "Unknown", MAX_PRESET_NAME);
        p.isDefault = obj["isDefault"] | false;

        JsonArray tc = obj["tempCurve"].as<JsonArray>();
        p.tempCurveSize = 0;
        for (JsonObject pt : tc) {
            if (p.tempCurveSize >= MAX_CURVE_POINTS) break;
            p.tempCurve[p.tempCurveSize] = {
                pt["trigger"].as<float>(),
                pt["speed"].as<uint8_t>()
            };
            p.tempCurveSize++;
        }

        JsonArray hc = obj["humidityCurve"].as<JsonArray>();
        p.humidityCurveSize = 0;
        for (JsonObject pt : hc) {
            if (p.humidityCurveSize >= MAX_CURVE_POINTS) break;
            p.humidityCurve[p.humidityCurveSize] = {
                pt["trigger"].as<float>(),
                pt["speed"].as<uint8_t>()
            };
            p.humidityCurveSize++;
        }

        _presets.push_back(p);
    }
}

void PresetManager::savePresets() {
    JsonDocument doc;
    JsonArray arr = doc["presets"].to<JsonArray>();

    for (const auto& p : _presets) {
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

    File f = LittleFS.open(PRESETS_FILE, "w");
    if (f) {
        serializeJson(doc, f);
        f.close();
    }
}

const Preset* PresetManager::getPreset(const char* name) const {
    for (const auto& p : _presets) {
        if (strcmp(p.name, name) == 0) return &p;
    }
    return nullptr;
}

const Preset* PresetManager::getActivePreset() const {
    return getPreset(_activePresetName);
}

bool PresetManager::addPreset(const Preset& preset) {
    if (_presets.size() >= MAX_PRESETS) return false;
    if (getPreset(preset.name) != nullptr) return false;
    _presets.push_back(preset);
    savePresets();
    return true;
}

bool PresetManager::updatePreset(const char* name, const Preset& preset) {
    for (auto& p : _presets) {
        if (strcmp(p.name, name) == 0) {
            bool wasDefault = p.isDefault;
            p = preset;
            p.isDefault = wasDefault;
            savePresets();
            return true;
        }
    }
    return false;
}

bool PresetManager::deletePreset(const char* name) {
    for (auto it = _presets.begin(); it != _presets.end(); ++it) {
        if (strcmp(it->name, name) == 0) {
            if (it->isDefault) return false;
            _presets.erase(it);
            savePresets();
            return true;
        }
    }
    return false;
}

void PresetManager::setActivePreset(const char* name) {
    if (getPreset(name) == nullptr) return;
    strncpy(_activePresetName, name, MAX_PRESET_NAME - 1);

    File f = LittleFS.open(ACTIVE_FILE, "w");
    if (f) {
        f.print(_activePresetName);
        f.close();
    }
}
