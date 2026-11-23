#include "ThermalRunaway.h"
#include "../../include/AppConfig.h"

void ThermalRunaway::begin(uint32_t now) {
    lastSampleAt_ = now;
    hasSample_ = false;
    state_ = State::NORMAL;
}

ThermalRunaway::State ThermalRunaway::update(uint32_t now) {
    
    if (hasSample_ && static_cast<uint32_t>(now - lastSampleAt_) < THERMAL_SAMPLE_INTERVAL_MS) {
        return state_;
    }

    lastSampleAt_ = now;
    temperatureC_ = temperatureRead();
    hasSample_ = true;

    switch (state_) {
        
        case State::NORMAL:
            if (temperatureC_ >= THERMAL_PROTECTION_TEMP_C) {
                state_ = State::PROTECTION;
            } else if (temperatureC_ >= THERMAL_WARNING_TEMP_C) {
                state_ = State::WARNING;
            }
            break;

        case State::WARNING:
            if (temperatureC_ >= THERMAL_PROTECTION_TEMP_C) {
                state_ = State::PROTECTION;
            } else if (temperatureC_ < THERMAL_WARNING_TEMP_C) {
                state_ = State::NORMAL;
            }
            break;

        case State::PROTECTION:
            // A lower recovery threshold provides hysteresis and prevents
            // rapid toggling if the reading hovers near the trip point.
            if (temperatureC_ <= THERMAL_RECOVERY_TEMP_C) {
                state_ = (temperatureC_ >= THERMAL_WARNING_TEMP_C)
                    ? State::WARNING
                    : State::NORMAL;
            }
            break;
    }

    return state_;
}
