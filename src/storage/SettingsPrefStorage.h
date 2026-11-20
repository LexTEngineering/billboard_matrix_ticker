#pragma once

#include <Preferences.h>
#include "../model/BillboardModel.h"

class SettingsPrefStorage {
public:
    bool begin();
    bool load(BillboardModel& settings);
    bool save(const BillboardModel& settings);
    bool resetToDefaults(BillboardModel& settings);

private:
    Preferences preferences_;
    bool migrate(uint16_t storedVersion, BillboardModel& settings);

    bool isOpen_ = false;
};
