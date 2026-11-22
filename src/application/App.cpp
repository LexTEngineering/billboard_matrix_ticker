#include "App.h"
#include "../../include/AppConfig.h"

#include <esp_system.h>

void App::begin() {
    
    Serial.printf("BILLBOARD_VERSION: %s \n",BILLBOARD_VERSION);
    
    randomSeed(esp_random());

    // BillboardModel initializes itself with defaults in its constructor.
    // Load persisted settings over those defaults when Preferences is available.
    if (settingsPrefStorage_.begin()) {
        settingsPrefStorage_.load(model_);
    }

    model_.sanitize();

    display_.begin(0);
    display_.setBrightnessFromSetting(model_.brightness);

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

    billboard_.update(now);

    webConfigServer_.update(now);

    // The indicator follows the server's real active state, including an
    // automatic timeout or browser-requested exit.
    display_.setConfigurationIndicator(webConfigServer_.isActive());
    
    
    printChipTemperature(now);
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


