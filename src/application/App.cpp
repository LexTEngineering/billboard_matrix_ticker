#include "App.h"
#include "../../include/AppConfig.h"

#include <esp_system.h>

uint8_t App::brightnessFromSetting(uint8_t bValue) const {
    // Preserve the original brightness curve:
    // 1-2 => x8, 3-8 => x10, 9-10 => x11.
    uint16_t brightness;

    if (bValue <= 2) {
        brightness = bValue * 8;
    } else if (bValue >= 9) { 
      brightness = bValue * 11;
    } else {
        brightness = bValue * 10;
    }

    if (brightness > MATRIX_BRIGHTNESS_LIMIT) {
        brightness = MATRIX_BRIGHTNESS_LIMIT;
    }

    return static_cast<uint8_t>(brightness);
}

void App::begin() {
    
    Serial.printf("BILLBOARD_VERSION: %s \n",BILLBOARD_VERSION);
    
    randomSeed(esp_random());

    model_.setDefaults();

    if (settingsPrefStorage_.begin()) {
        settingsPrefStorage_.load(model_);
    }

    model_.sanitize();

    display_.begin(brightnessFromSetting(model_.brightness));
    
    billboard_.begin();
}

void App::update() {
    billboard_.update(millis());
}
