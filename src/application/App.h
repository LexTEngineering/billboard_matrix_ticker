#pragma once

#include "../model/BillboardModel.h"
#include "../storage/SettingsPrefStorage.h"
#include "../display/MatrixDisplay.h"
#include "../billboard/Billboard.h"

class App {
public:
    void begin();
    void update();

private:
    uint8_t brightnessFromSetting(uint8_t setting) const;

    BillboardModel model_;
    SettingsPrefStorage settingsPrefStorage_;
    MatrixDisplay display_;
    
    Billboard billboard_{display_, model_};
};
