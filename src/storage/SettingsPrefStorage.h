#pragma once

#include <Preferences.h>
#include "../model/BillboardModel.h"

class SettingsPrefStorage {
public:
    bool begin();
    bool load(BillboardModel& model);
    bool save(const BillboardModel& model);
    bool resetToDefaults(BillboardModel& model);

private:
    Preferences preferences_;
    bool migrate(uint16_t storedVersion, BillboardModel& model);

    bool isOpen_ = false;
};
