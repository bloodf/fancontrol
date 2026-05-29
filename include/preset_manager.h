#pragma once

#include "config.h"
#include <vector>

class PresetManager {
public:
    void begin();
    void loadPresets();
    void savePresets();

    const std::vector<Preset>& getPresets() const { return _presets; }
    const Preset* getPreset(const char* name) const;
    const Preset* getActivePreset() const;

    bool addPreset(const Preset& preset);
    bool updatePreset(const char* name, const Preset& preset);
    bool deletePreset(const char* name);
    void setActivePreset(const char* name);

    const char* getActivePresetName() const { return _activePresetName; }

private:
    std::vector<Preset> _presets;
    char _activePresetName[MAX_PRESET_NAME] = "Balanced";

    void initDefaults();
};
