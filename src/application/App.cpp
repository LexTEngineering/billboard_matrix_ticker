#include "App.h"
#include "../../include/AppConfig.h"

#include <esp_system.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

void App::begin() {
    
    Serial.printf("BILLBOARD_VERSION: %s \n",BILLBOARD_VERSION);
    
    randomSeed(esp_random());

    // BillboardModel initializes itself with defaults in its constructor.
    // Load persisted settings over those defaults when Preferences is available.
    if (settingsPrefStorage_.begin()) {
        settingsPrefStorage_.load(model_);
    }

    model_.sanitize();

    display_.begin(0, model_.matrixRotation);
    display_.setBrightnessFromSetting(model_.brightness);

    thermalRunaway_.begin(millis());

    billboard_.begin();

    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

    DeviceConfigSessionConfig sessionConfig;
    sessionConfig.ssid = AP_SSID;
    sessionConfig.password = AP_PASSWORD;
    sessionConfig.channel = AP_CHANNEL;
    sessionConfig.maxConnections = AP_MAX_CONNECTIONS;
    sessionConfig.noClientTimeoutMs = AP_NO_CLIENT_TIMEOUT_MS;
    sessionConfig.heartbeatTimeoutMs = AP_HEARTBEAT_TIMEOUT_MS;
    sessionConfig.disconnectGraceMs = AP_DISCONNECT_GRACE_MS;
    sessionConfig.exitDelayMs = AP_EXIT_DELAY_MS;

    configSession_.begin(sessionConfig);

    webConfigServer_.begin();
}

void App::update() {

    const uint32_t now = millis();

    updateBootButton(now);
    printTouchDiagnostic(now);

    billboard_.update(now);

    webConfigServer_.update(now);

    display_.setConfigurationIndicator(webConfigServer_.isActive()); // Indicator follows the server's real active state, including an automatic timeout or browser-requested exit.
    
    updateThermalProtection(now);

    printChipTemperature(now);

    printMemoryStats(now);
    
}

void App::updateThermalProtection(uint32_t now) {
    
    const ThermalRunaway::State state = thermalRunaway_.update(now);

    if (state != lastThermalState_) {
    
        switch (state) {
    
            case ThermalRunaway::State::NORMAL:
                Serial.printf("[THERMAL] Normal: %.1f C / %.1f F. Restoring display.\n",
                              thermalRunaway_.temperatureC(),
                              thermalRunaway_.temperatureF());
                display_.setThermalProtection(false, now);
                display_.setBrightnessFromSetting(model_.brightness);
                break;

            case ThermalRunaway::State::WARNING:
                Serial.printf("[THERMAL] Warning: %.1f C / %.1f F.\n",
                              thermalRunaway_.temperatureC(),
                              thermalRunaway_.temperatureF());
                break;

            case ThermalRunaway::State::PROTECTION:
                Serial.printf("[THERMAL] PROTECTION: %.1f C / %.1f F. Reducing display activity.\n",
                              thermalRunaway_.temperatureC(),
                              thermalRunaway_.temperatureF());
                display_.setThermalProtection(true, now);
                break;
        }
        lastThermalState_ = state;
    }
}

void App::printChipTemperature(uint32_t now) {
  
  static uint32_t lastTempCheckAt_ = now;
  
  if (static_cast<uint32_t>(now - lastTempCheckAt_) < APP_GETTEEMP_POLL_INTERVAL_MS) {
      return;
  }
  
  lastTempCheckAt_ = now;
  
  float tempC = temperatureRead();
  float tempF = (tempC * 1.8f) + 32.0f;
  Serial.printf("Chip Temperature: %.2f °F\n", tempF);
}


void App::printMemoryStats(uint32_t now) {

    static uint32_t lastMemoryCheckAt_ = now;

    if (static_cast<uint32_t>(now - lastMemoryCheckAt_) < APP_GETTEEMP_POLL_INTERVAL_MS) {
        return;
    }

    lastMemoryCheckAt_ = now;

    const size_t freeHeapBytes = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    const size_t largestFreeBlockBytes = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);

    // ESP-IDF's FreeRTOS port reports this high-water mark in bytes.
    // It is the minimum unused stack space observed since this task started.
    const UBaseType_t stackHighWaterBytes = uxTaskGetStackHighWaterMark(nullptr);

    Serial.printf(
        "[MEMORY] Free heap: %u B | Largest free block: %u B | Loop task stack min-free: %u B\n",
        static_cast<unsigned>(freeHeapBytes),
        static_cast<unsigned>(largestFreeBlockBytes),
        static_cast<unsigned>(stackHighWaterBytes)
    );
}

void App::printTouchDiagnostic(uint32_t now) {

    if (static_cast<uint32_t>(now - lastTouchDiagnosticAt_) <
        APP_TOUCH_DIAGNOSTIC_INTERVAL_MS) {
        return;
    }

    lastTouchDiagnosticAt_ = now;

    const uint32_t touchValue = touchRead(CONFIG_TOUCH_PIN);
    Serial.printf("[TOUCH] GPIO%u raw: %lu\\n",
                  CONFIG_TOUCH_PIN,
                  static_cast<unsigned long>(touchValue));
}


void App::updateBootButton(uint32_t now) {
  
    if (static_cast<uint32_t>(now - lastButtonCheckAt_) < APP_BUTTON_POLL_INTERVAL_MS) {
        return;
    }

    lastButtonCheckAt_ = now;

    const bool pressed = digitalRead(BOOT_BUTTON_PIN) == LOW;

    if (!pressed) {
        bootButtonPressedAt_ = 0;
        bootButtonHoldTriggered_ = false;
        return;
    }

    if (bootButtonPressedAt_ == 0) {
        bootButtonPressedAt_ = now;
        return;
    }

    if (!bootButtonHoldTriggered_ &&
        static_cast<uint32_t>(now - bootButtonPressedAt_) >= AP_BUTTON_HOLD_MS) {
        bootButtonHoldTriggered_ = true;
        if (!webConfigServer_.isActive()) {
            if (webConfigServer_.start(now)) {
                display_.setConfigurationIndicator(true);
                Serial.println("[APP] Configuration mode active.");
            } else {
                Serial.println("[APP] Could not start configuration mode.");
            }
        } else {
            // A second deliberate hold toggles configuration mode off.
            webConfigServer_.stop();
            display_.setConfigurationIndicator(false);
            Serial.println("[APP] Configuration mode stopped by BOOT button.");
        }
    }
}

