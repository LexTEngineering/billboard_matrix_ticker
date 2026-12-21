#include "App.h"
#include "../../include/AppConfig.h"
#include <math.h>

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
    appliedRotation_ = model_.matrixRotation;
    if (model_.autoRotateScreen) {
        beginImu();
    }
    display_.setBrightnessFromSetting(model_.brightness);

    thermalRunaway_.begin(millis());

    billboard_.begin();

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

    updateTouchInput(now);

    billboard_.update(now);

    webConfigServer_.update(now);

    updateAutoRotation(now);

    display_.setConfigurationIndicator(webConfigServer_.isActive()); // Indicator follows the server's real active state, including an automatic timeout or browser-requested exit.
    
    updateThermalProtection(now);

    printChipTemperature(now);

    // printMemoryStats(now);
    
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
  // Serial.printf("Chip Temperature: %.2f °F\n", tempF);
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

void App::updateTouchInput(uint32_t now) {

    if (static_cast<uint32_t>(now - lastTouchCheckAt_) <
        APP_TOUCH_POLL_INTERVAL_MS) {
        return;
    }

    lastTouchCheckAt_ = now;

    const bool touched =
        touchRead(CONFIG_TOUCH_PIN) > TOUCH_ACTIVATION_THRESHOLD;

    if (!touched) {
        touchPressedAt_ = 0;
        touchHoldTriggered_ = false;
        return;
    }

    if (touchPressedAt_ == 0) {
        touchPressedAt_ = now;
        return;
    }

    if (!touchHoldTriggered_ &&
        static_cast<uint32_t>(now - touchPressedAt_) >= AP_TOUCH_HOLD_MS) {
        touchHoldTriggered_ = true;
        if (!webConfigServer_.isActive()) {
            if (webConfigServer_.start(now)) {
                display_.setConfigurationIndicator(true);
                Serial.println("[APP] Configuration mode active.");
            } else {
                Serial.println("[APP] Could not start configuration mode.");
            }
        } else {
            // A second deliberate touch-and-hold toggles configuration mode off.
            webConfigServer_.stop();
            display_.setConfigurationIndicator(false);
            Serial.println("[APP] Configuration mode stopped by touch input.");
        }
    }
}

/*
  int configResult = imu_.configAccelerometer(
      SensorQMI8658::ACC_RANGE_2G,
      SensorQMI8658::ACC_ODR_LOWPOWER_21Hz,
      SensorQMI8658::LPF_MODE_0,
      true,
      false
  );

  Serial.printf("[IMU] WHOAMI: 0x%02X | Config result: %d\n",
                imu_.whoAmI(), configResult);

  bool enabled = imu_.enableAccelerometer();

  Serial.printf("[IMU] Enable result: %s\n",
                enabled ? "SUCCESS" : "FAILED");

  if (configResult != 0 || !enabled) {
      imuReady_ = false;
      Serial.println("[IMU] Setup failed; using manual rotation.");
      return;
  }*/

void App::beginImu() {

    // SensorQMI8658::begin() configures Wire with the board's dedicated pins.
    // A failed sensor must never prevent the billboard from starting.
    imuInitAttempted_ = true;

    if (!imu_.begin(Wire, QMI8658_L_SLAVE_ADDRESS, IMU_I2C_SDA_PIN, IMU_I2C_SCL_PIN)) {
        imuReady_ = false;
        Serial.println("[IMU] QMI8658 not detected; using manual rotation.");
        return;
    }

    int configResult = imu_.configAccelerometer(
        SensorQMI8658::ACC_RANGE_2G,
        SensorQMI8658::ACC_ODR_LOWPOWER_21Hz,
        SensorQMI8658::LPF_MODE_0,
        true,
        false
    );
        

    Serial.printf("[IMU] Config result: %d\n", configResult);

    bool enabled = imu_.enableAccelerometer();

    Serial.printf("[IMU] Enable result: %s\n", enabled ? "SUCCESS" : "FAILED");

    if (configResult != 0 || !enabled) {
        imuReady_ = false;
        Serial.println("[IMU] Setup failed; using manual rotation.");
        return;
    }

    imuReady_ = true;
    lastImuPollAt_ = millis();

    Serial.printf("[IMU] QMI8658 ready (ID 0x%02X), accelerometer only.\n", imu_.getChipID());
}


void App::updateAutoRotation(uint32_t now) {
    if (model_.autoRotateScreen && !imuInitAttempted_) {
        beginImu();
    }

    if (!model_.autoRotateScreen || !imuReady_) {
        if (appliedRotation_ != model_.matrixRotation) {
            display_.matrix().setRotation(model_.matrixRotation);
            appliedRotation_ = model_.matrixRotation;
        }
        pendingRotationSamples_ = 0;
        return;
    }

    if (static_cast<uint32_t>(now - lastImuPollAt_) < IMU_POLL_INTERVAL_MS) {
        return;
    }
    lastImuPollAt_ = now;

    if (!imu_.getDataReady()) {
        return;
    }

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!imu_.getAccelerometer(x, y, z)) {
        return;
    }

    // Ignore near-flat/ambiguous readings. The dominant horizontal gravity
    // axis determines orientation; sign distinguishes the two directions.
    const float ax = fabsf(x);
    const float ay = fabsf(y);
    if (ax < 0.65f && ay < 0.65f) {
        pendingRotationSamples_ = 0;
        return;
    }

    uint8_t detectedRotation;
    if (ax >= ay) {
        detectedRotation = (x >= 0.0f) ? 0 : 2;
    } else {
        detectedRotation = (y >= 0.0f) ? 1 : 3;
    }

    if (detectedRotation != pendingRotation_) {
        pendingRotation_ = detectedRotation;
        pendingRotationSamples_ = 1;
        return;
    }

    if (pendingRotationSamples_ < IMU_STABLE_SAMPLE_COUNT) {
        ++pendingRotationSamples_;
    }

    if (pendingRotationSamples_ >= IMU_STABLE_SAMPLE_COUNT &&
        detectedRotation != appliedRotation_) {
        display_.matrix().setRotation(detectedRotation);
        appliedRotation_ = detectedRotation;
    }
}
/*
int configResult = imu_.configAccelerometer(
    SensorQMI8658::ACC_RANGE_2G,
    SensorQMI8658::ACC_ODR_LOWPOWER_21Hz,
    SensorQMI8658::LPF_MODE_0,
    true,
    false
);

Serial.printf("[IMU] WHOAMI: 0x%02X | Config result: %d\n", imu_.whoAmI(), configResult);

bool enabled = imu_.enableAccelerometer();

Serial.printf("[IMU] Enable result: %s\n", enabled ? "SUCCESS" : "FAILED");

if (configResult != 0 || !enabled) {
    imuReady_ = false;
    Serial.println("[IMU] Setup failed; using manual rotation.");
    return;
}
*/
