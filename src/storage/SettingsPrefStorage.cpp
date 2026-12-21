#include "SettingsPrefStorage.h"
#include "../../include/AppConfig.h"

bool SettingsPrefStorage::begin() {
    isOpen_ = preferences_.begin("billboard", false);
    
    return isOpen_;
    // FOR TESTIN'!!! override so we can test other settings...
    // return false;
}

bool SettingsPrefStorage::load(BillboardModel& model) {
    
    if (!isOpen_) {
        
        model.setDefaults();
        
        Serial.printf("Pref Msg: %s \n", model.message.c_str());
        
        return false;
    }
    

    const uint16_t storedVersion = preferences_.getUShort("version", 0);

    if (storedVersion != SETTINGS_VERSION) {
        // Version 0 is a fresh device (no saved schema yet).
        // For a future schema change, add a case to migrate() for each
        // older version whose stored fields can be preserved.
        if (storedVersion < SETTINGS_VERSION &&
            migrate(storedVersion, model)) {
            return save(model);
        }

        // Unknown or newer schema: do not interpret incompatible data.
        model.setDefaults();
        return save(model);
    }
    
    model.message = preferences_.getString("message", DEFAULT_MESSAGE);
    model.color = preferences_.getString("color", DEFAULT_COLOR);
    model.speed = preferences_.getUChar("speed", DEFAULT_SPEED);
    model.brightness = preferences_.getUChar("bright", DEFAULT_BRIGHTNESS);
    model.fontId = preferences_.getUChar("font", DEFAULT_FONT);
    model.matrixRotation = preferences_.getUChar("rotation", DEFAULT_MATRIX_ROTATION);
    model.autoRotateScreen = preferences_.getBool("autoRotate", false);

    model.sanitize();
    return true;
}

bool SettingsPrefStorage::migrate(uint16_t storedVersion, BillboardModel& model) {

    switch (storedVersion) {
        case 0:
            // First installation: there are no prior user settings to migrate.
            model.setDefaults();
            return true;

        case 2:
            // Version 2 added manual matrix rotation. Preserve it and default
            // the new automatic-rotation preference to off.
            model.message = preferences_.getString("message", DEFAULT_MESSAGE);
            model.color = preferences_.getString("color", DEFAULT_COLOR);
            model.speed = preferences_.getUChar("speed", DEFAULT_SPEED);
            model.brightness = preferences_.getUChar("bright", DEFAULT_BRIGHTNESS);
            model.fontId = preferences_.getUChar("font", DEFAULT_FONT);
            model.matrixRotation = preferences_.getUChar("rotation", DEFAULT_MATRIX_ROTATION);
            model.autoRotateScreen = false;
            model.sanitize();
            return true;

        case 1:
            // Version 1 did not include matrix rotation. Preserve all existing
            // user settings and initialize the new preference to its old
            // hardcoded orientation.
            model.message = preferences_.getString("message", DEFAULT_MESSAGE);
            model.color = preferences_.getString("color", DEFAULT_COLOR);
            model.speed = preferences_.getUChar("speed", DEFAULT_SPEED);
            model.brightness = preferences_.getUChar("bright", DEFAULT_BRIGHTNESS);
            model.fontId = preferences_.getUChar("font", DEFAULT_FONT);
            model.matrixRotation = DEFAULT_MATRIX_ROTATION;
            model.autoRotateScreen = false;
            model.sanitize();
            return true;

        default:
            return false;
    }
}

bool SettingsPrefStorage::save(const BillboardModel& model) {
    if (!isOpen_) {
        return false;
    }

    BillboardModel cleanSettings = model;
    cleanSettings.sanitize();

    bool ok = true;
    ok &= preferences_.putString("message", cleanSettings.message) > 0;
    ok &= preferences_.putString("color", cleanSettings.color) > 0;
    ok &= preferences_.putUChar("speed", cleanSettings.speed) > 0;
    ok &= preferences_.putUChar("bright", cleanSettings.brightness) > 0;
    ok &= preferences_.putUChar("font", cleanSettings.fontId) > 0;
    ok &= preferences_.putUChar("rotation", cleanSettings.matrixRotation) > 0;
    ok &= preferences_.putBool("autoRotate", cleanSettings.autoRotateScreen);
    ok &= preferences_.putUShort("version", SETTINGS_VERSION) > 0;

    return ok;
}

bool SettingsPrefStorage::resetToDefaults(BillboardModel& model) {
    model.setDefaults();
    return save(model);
}
