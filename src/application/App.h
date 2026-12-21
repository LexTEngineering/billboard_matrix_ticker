// Copyright (c) 2026 Lex Talkington @ LexTEngineering - Released under the MIT License
#pragma once

#include "../model/BillboardModel.h"
#include "../storage/SettingsPrefStorage.h"
#include "../display/MatrixDisplay.h"
#include "../billboard/Billboard.h"
#include "../network/DeviceConfigSession.h"
#include "../network/WebConfigServer.h"
#include "ThermalRunaway.h"
#include "../SensorLib/src/SensorQMI8658.hpp"

class App {
public:
    void begin();
    void update();
    

private:
    void updateThermalProtection(uint32_t now);
    void printChipTemperature(uint32_t now);
    void printMemoryStats(uint32_t now);
    void updateTouchInput(uint32_t now);
    void beginImu();
    void updateAutoRotation(uint32_t now);

    SensorQMI8658 imu_;
    bool imuReady_ = false;
    bool imuInitAttempted_ = false;
    uint32_t lastImuPollAt_ = 0;
    uint8_t pendingRotation_ = 0;
    uint8_t pendingRotationSamples_ = 0;
    uint8_t appliedRotation_ = 0;

    ThermalRunaway thermalRunaway_;
    BillboardModel model_;
    SettingsPrefStorage settingsPrefStorage_;
    MatrixDisplay display_;
    
    Billboard billboard_{display_, model_};
    DeviceConfigSession configSession_;
    WebConfigServer webConfigServer_{configSession_, model_, settingsPrefStorage_, billboard_, display_};

    uint32_t lastTouchCheckAt_ = 0;
    uint32_t touchPressedAt_ = 0;
    bool touchHoldTriggered_ = false;
    ThermalRunaway::State lastThermalState_ = ThermalRunaway::State::NORMAL;
};
