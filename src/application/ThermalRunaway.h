#pragma once

#include <Arduino.h>

// Monitors the ESP32 internal temperature estimate and applies hysteresis
// before entering or leaving the reduced-power protection state.
class ThermalRunaway {

public:
    enum class State : uint8_t {
        NORMAL,
        WARNING,
        PROTECTION
    };

    void begin(uint32_t now);
    State update(uint32_t now);

    State state() const { return state_; }
    float temperatureC() const { return temperatureC_; }
    float temperatureF() const { return (temperatureC_ * 1.8f) + 32.0f; }
    bool isProtecting() const { return state_ == State::PROTECTION; }

private:

    State state_ = State::NORMAL;
    float temperatureC_ = 0.0f;
    uint32_t lastSampleAt_ = 0;
    bool hasSample_ = false;
    
};
