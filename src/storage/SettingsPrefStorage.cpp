#include "SettingsPrefStorage.h"
#include "../../include/AppConfig.h"

bool SettingsPrefStorage::begin() {
    isOpen_ = preferences_.begin("billboard", false);
    // override so we can test other settings...
    // return isOpen_;
    return false;
}

bool SettingsPrefStorage::load(BillboardModel& settings) {
    
    if (!isOpen_) {
        
        
        settings.setDefaults();
        
        Serial.printf("Pref Msg: %s \n", settings.message.c_str());
        
        return false;
    }
    

    const uint16_t storedVersion = preferences_.getUShort("version", 0);

    if (storedVersion != SETTINGS_VERSION) {
        // Version 0 is a fresh device (no saved schema yet).
        // For a future schema change, add a case to migrate() for each
        // older version whose stored fields can be preserved.
        if (storedVersion < SETTINGS_VERSION &&
            migrate(storedVersion, settings)) {
            return save(settings);
        }

        // Unknown or newer schema: do not interpret incompatible data.
        settings.setDefaults();
        return save(settings);
    }
    
    settings.message = preferences_.getString("message", DEFAULT_MESSAGE);
    settings.color = preferences_.getString("color", DEFAULT_COLOR);
    settings.speed = preferences_.getUChar("speed", DEFAULT_SPEED);
    settings.brightness = preferences_.getUChar("bright", DEFAULT_BRIGHTNESS);
    settings.fontId = preferences_.getUChar("font", DEFAULT_FONT);

    settings.sanitize();
    return true;
}

bool SettingsPrefStorage::migrate(
    uint16_t storedVersion,
    BillboardModel& settings) {

    switch (storedVersion) {
        case 0:
            // First installation: there are no prior user settings to migrate.
            settings.setDefaults();
            return true;

        // Example for a future version 2:
        // case 1:
        //     Load version-1 keys here, preserve compatible values,
        //     populate any new fields with defaults, then return true.

        default:
            return false;
    }
}

bool SettingsPrefStorage::save(const BillboardModel& settings) {
    if (!isOpen_) {
        return false;
    }

    BillboardModel cleanSettings = settings;
    cleanSettings.sanitize();

    bool ok = true;
    ok &= preferences_.putString("message", cleanSettings.message) > 0;
    ok &= preferences_.putString("color", cleanSettings.color) > 0;
    ok &= preferences_.putUChar("speed", cleanSettings.speed) > 0;
    ok &= preferences_.putUChar("bright", cleanSettings.brightness) > 0;
    ok &= preferences_.putUChar("font", cleanSettings.fontId) > 0;
    ok &= preferences_.putUShort("version", SETTINGS_VERSION) > 0;

    return ok;
}

bool SettingsPrefStorage::resetToDefaults(BillboardModel& settings) {
    settings.setDefaults();
    return save(settings);
}
