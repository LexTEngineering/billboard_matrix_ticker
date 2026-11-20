#include "DeviceConfigSession.h"
#include <cstring>

bool DeviceConfigSession::begin(const DeviceConfigSessionConfig& config) {
    config_ = config;
    configured_ = config_.ssid && config_.password &&
                  strlen(config_.ssid) > 0 && strlen(config_.password) >= 8;
    if (!configured_) {
        Serial.println("[CONFIG SESSION] Invalid SoftAP configuration (password must be at least 8 characters).");
    }
    return configured_;
}

bool DeviceConfigSession::start(uint32_t now) {
    if (!configured_) return false;
    if (active_) return true;

    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(config_.ssid, config_.password, config_.channel,
                     false, config_.maxConnections)) {
        Serial.println("[CONFIG SESSION] SoftAP startup failed.");
        WiFi.mode(WIFI_OFF);
        return false;
    }

    startedAt_ = now;
    lastHeartbeatAt_ = now;
    hasSeenClient_ = false;
    hasSeenHeartbeat_ = false;
    firstClientAt_ = 0;
    gracePending_ = false;
    exitPending_ = false;
    shutdownDue_ = false;
    active_ = true;

    Serial.printf("[CONFIG SESSION] AP '%s' started at http://%s\n",
                  config_.ssid, WiFi.softAPIP().toString().c_str());
    return true;
}

void DeviceConfigSession::update(uint32_t now) {
    if (!active_ || shutdownDue_) return;

    if (exitPending_) {
        if (static_cast<uint32_t>(now - exitRequestedAt_) >= config_.exitDelayMs) {
            shutdownDue_ = true;
        }
        return;
    }

    const uint8_t stationCount = WiFi.softAPgetStationNum();
    if (stationCount > 0) {
        if (!hasSeenClient_) firstClientAt_ = now;
        hasSeenClient_ = true;
        // A station reconnecting cancels a station-disconnect grace period.
        if (!hasSeenHeartbeat_) cancelGracePeriod();
    } else if (hasSeenClient_ && !gracePending_) {
        startGracePeriod(now);
    }

    // If the phone remains associated after its browser closes, heartbeat
    // expiry detects the abandoned browser session.
    if (hasSeenHeartbeat_ &&
        static_cast<uint32_t>(now - lastHeartbeatAt_) >= config_.heartbeatTimeoutMs) {
        startGracePeriod(now);
    }

    // Also retire an AP that was started but never used.
    if (!hasSeenClient_ &&
        static_cast<uint32_t>(now - startedAt_) >= config_.noClientTimeoutMs) {
        startGracePeriod(now);
    }

    // A phone may join the Wi-Fi but never open the configuration page.
    if (hasSeenClient_ && !hasSeenHeartbeat_ &&
        static_cast<uint32_t>(now - firstClientAt_) >= config_.heartbeatTimeoutMs) {
        startGracePeriod(now);
    }

    if (gracePending_) {
        const bool browserReturned = hasSeenHeartbeat_ &&
            static_cast<uint32_t>(now - lastHeartbeatAt_) < config_.heartbeatTimeoutMs;
        const bool stationReturned = WiFi.softAPgetStationNum() > 0;
        if (browserReturned || (stationReturned && !hasSeenHeartbeat_)) {
            cancelGracePeriod();
        } else if (static_cast<uint32_t>(now - graceStartedAt_) >= config_.disconnectGraceMs) {
            shutdownDue_ = true;
        }
    }
}

void DeviceConfigSession::noteBrowserHeartbeat(uint32_t now) {
    if (!active_ || exitPending_) return;
    hasSeenHeartbeat_ = true;
    lastHeartbeatAt_ = now;
    cancelGracePeriod();
}

void DeviceConfigSession::requestExit(uint32_t now) {
    if (!active_ || exitPending_) return;
    exitPending_ = true;
    exitRequestedAt_ = now;
    Serial.println("[CONFIG SESSION] Browser requested exit; delayed shutdown scheduled.");
}

void DeviceConfigSession::startGracePeriod(uint32_t now) {
    if (gracePending_) return;
    gracePending_ = true;
    graceStartedAt_ = now;
    // Serial.println("[CONFIG SESSION] Connection inactivity detected; grace period started.");
}

void DeviceConfigSession::cancelGracePeriod() {
    gracePending_ = false;
}

void DeviceConfigSession::stop() {
    if (!active_) return;
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    active_ = false;
    hasSeenClient_ = false;
    hasSeenHeartbeat_ = false;
    gracePending_ = false;
    exitPending_ = false;
    shutdownDue_ = false;
    Serial.println("[CONFIG SESSION] AP stopped; Wi-Fi disabled.");
}
