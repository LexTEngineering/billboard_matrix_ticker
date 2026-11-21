#pragma once

#include <Arduino.h>
#include <WiFi.h>

// Reusable SoftAP/session lifecycle. It deliberately knows nothing about the
// product settings, HTTP routes, or display.
struct DeviceConfigSessionConfig {
    const char* ssid = "BillboardBroach";
    const char* password = "billboard"; // Development credential; replace before product release.
    uint8_t channel = 1;
    uint8_t maxConnections = 1;
    uint32_t noClientTimeoutMs = 180000UL;
    uint32_t heartbeatTimeoutMs = 60000UL;
    uint32_t disconnectGraceMs = 15000UL;
    uint32_t exitDelayMs = 900UL;
};

class DeviceConfigSession {

public:
    bool begin(const DeviceConfigSessionConfig& config = DeviceConfigSessionConfig());
    bool start(uint32_t now);
    void update(uint32_t now);
    void stop();

    void noteBrowserHeartbeat(uint32_t now);
    void requestExit(uint32_t now);

    bool isActive() const { return active_; }
    bool shouldStop() const { return shutdownDue_; }
    const char* ssid() const { return config_.ssid; }
    String ipAddress() const { return WiFi.softAPIP().toString(); }

private:
    DeviceConfigSessionConfig config_;
    bool configured_ = false;
    bool active_ = false;
    bool hasSeenClient_ = false;
    bool hasSeenHeartbeat_ = false;
    bool gracePending_ = false;
    bool exitPending_ = false;
    bool shutdownDue_ = false;
    uint32_t startedAt_ = 0;
    uint32_t lastHeartbeatAt_ = 0;
    uint32_t firstClientAt_ = 0;
    uint32_t graceStartedAt_ = 0;
    uint32_t exitRequestedAt_ = 0;

    void startGracePeriod(uint32_t now);
    void cancelGracePeriod();
};
