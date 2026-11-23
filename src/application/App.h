#pragma once

#include "../model/BillboardModel.h"
#include "../storage/SettingsPrefStorage.h"
#include "../display/MatrixDisplay.h"
#include "../billboard/Billboard.h"
#include "../network/DeviceConfigSession.h"
#include "../network/WebConfigServer.h"

class App {
public:
    void begin();
    void update();
    

private:
    void printChipTemperature(uint32_t now);
    void printMemoryStats(uint32_t now);
    void updateBootButton(uint32_t now);

    BillboardModel model_;
    SettingsPrefStorage settingsPrefStorage_;
    MatrixDisplay display_;
    
    Billboard billboard_{display_, model_};
    DeviceConfigSession configSession_;
    WebConfigServer webConfigServer_{configSession_, model_, settingsPrefStorage_, billboard_, display_};

    uint32_t lastButtonCheckAt_ = 0;
    uint32_t bootButtonPressedAt_ = 0;
    bool bootButtonHoldTriggered_ = false;
};
