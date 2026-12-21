#include "WebConfigServer.h"
#include "web_config_page.h"
#include "../../include/AppConfig.h"

WebConfigServer::WebConfigServer(DeviceConfigSession& session,
                                 BillboardModel& model,
                                 SettingsPrefStorage& storage,
                                 Billboard& billboard,
                                 MatrixDisplay& display)
    : server_(80), session_(session), model_(model),
      storage_(storage), billboard_(billboard), display_(display) {}

bool WebConfigServer::begin() {
    if (!routesBound_) bindRoutes();
    return true;
}

void WebConfigServer::bindRoutes() {
    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/api/settings", HTTP_GET, [this]() { handleGetSettings(); });
    server_.on("/api/apply", HTTP_POST, [this]() { handleApply(); });
    server_.on("/api/heartbeat", HTTP_GET, [this]() { handleHeartbeat(); });
    server_.on("/api/exit", HTTP_POST, [this]() { handleExit(); });
    server_.onNotFound([this]() { server_.send(404, "text/plain", "Not found"); });
    routesBound_ = true;
}

bool WebConfigServer::start(uint32_t now) {
    if (active_) return true;
    if (!begin() || !session_.start(now)) return false;
    server_.begin();
    lastSessionUpdateAt_ = now - AP_SESSION_POLL_INTERVAL_MS;
    active_ = true;
    Serial.printf("[WEB CONFIG] Open http://%s\n", session_.ipAddress().c_str());
    return true;
}

void WebConfigServer::update(uint32_t now) {
    if (!active_) return;
    // HTTP servicing stays frequent; Wi-Fi/session housekeeping only needs
    // to sample station state and evaluate timeouts periodically.
    server_.handleClient();
    if (static_cast<uint32_t>(now - lastSessionUpdateAt_) >= AP_SESSION_POLL_INTERVAL_MS) {
        lastSessionUpdateAt_ = now;
        session_.update(now);
    }
    if (session_.shouldStop()) stop();
}

void WebConfigServer::stop() {
    if (!active_) {
        session_.stop();
        return;
    }
    server_.stop();
    session_.stop();
    active_ = false;
}

void WebConfigServer::handleRoot() {
    server_.sendHeader("Cache-Control", "no-store");
    server_.send_P(200, "text/html", WEB_CONFIG_PAGE);
}

String WebConfigServer::jsonEscape(const String& value) {
    String out;
    out.reserve(value.length() + 8);
    for (size_t i = 0; i < value.length(); ++i) {
        const char c = value[i];
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (static_cast<uint8_t>(c) >= 0x20) out += c;
    }
    return out;
}

void WebConfigServer::sendJson(int status, const String& body) {
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(status, "application/json", body);
}

void WebConfigServer::handleGetSettings() {
    String json = "{\"message\":\"" + jsonEscape(model_.message) +
        "\",\"color\":\"" + jsonEscape(model_.color) +
        "\",\"speed\":" + String(model_.speed) +
        ",\"brightness\":" + String(model_.brightness) +
        ",\"fontId\":" + String(model_.fontId) +
        ",\"matrixRotation\":" + String(model_.matrixRotation) +
        ",\"autoRotateScreen\":" + String(model_.autoRotateScreen ? "true" : "false") + "}";
    sendJson(200, json);
}

bool WebConfigServer::parseIntegerArg(const char* name, int minValue,
                                      int maxValue, int& value) {
    if (!server_.hasArg(name)) return false;
    const String raw = server_.arg(name);
    if (raw.length() == 0) return false;
    for (size_t i = 0; i < raw.length(); ++i) {
        if (raw[i] < '0' || raw[i] > '9') return false;
    }
    value = raw.toInt();
    return value >= minValue && value <= maxValue;
}

bool WebConfigServer::isValidColor(const String& value) const {
    if (value == "RAINBOW" || value == "RANDOM" || value == "REDS" ||
        value == "GREENS" || value == "BLUES") return true;
    if (value.length() != 7 || value[0] != '#') return false;
    for (uint8_t i = 1; i < 7; ++i) {
        const char c = value[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') ||
              (c >= 'a' && c <= 'f'))) return false;
    }
    return true;
}

void WebConfigServer::handleApply() {
    if (!session_.isActive()) {
        sendJson(503, "{\"message\":\"Configuration session is not active.\"}");
        return;
    }
    if (!server_.hasArg("message") || !server_.hasArg("color")) {
        sendJson(400, "{\"message\":\"Missing required settings.\"}");
        return;
    }

    BillboardModel candidate = model_;
    candidate.message = server_.arg("message");
    candidate.color = server_.arg("color");
    candidate.color.trim();
    candidate.color.toUpperCase();

    int speed = 0, brightness = 0, fontId = 0, matrixRotation = 0, autoRotateScreen = 0;
    if (candidate.message.length() == 0 || candidate.message.length() > MAX_MESSAGE_LENGTH) {
        sendJson(400, "{\"message\":\"Message must contain 1 to 512 characters.\"}");
        return;
    }
    if (!isValidColor(candidate.color)) {
        sendJson(400, "{\"message\":\"Choose a supported color or a #RRGGBB value.\"}");
        return;
    }      
    if (!parseIntegerArg("speed", 1, 10, speed) ||
        !parseIntegerArg("brightness", SETTINGS_BRIGHTNESS_MINIMUM, SETTINGS_BRIGHTNESS_LIMIT, brightness) ||
        !parseIntegerArg("fontId", 1, SETTINGS_TOTAL_FONT_OPTIONS, fontId) ||
        !parseIntegerArg("matrixRotation", 0, 3, matrixRotation) ||
        !parseIntegerArg("autoRotateScreen", 0, 1, autoRotateScreen)) {
        sendJson(400, "{\"message\":\"Speed, brightness, font, or matrix rotation selection is invalid.\"}");
        return;
    }

    candidate.speed = static_cast<uint8_t>(speed);
    candidate.brightness = static_cast<uint8_t>(brightness);
    candidate.fontId = static_cast<uint8_t>(fontId);
    candidate.matrixRotation = static_cast<uint8_t>(matrixRotation);
    candidate.autoRotateScreen = (autoRotateScreen == 1);
    candidate.sanitize();

    // Skip persistence and display work when the submitted settings are unchanged.
    const bool settingsChanged =
        candidate.message != model_.message ||
        candidate.color != model_.color ||
        candidate.speed != model_.speed ||
        candidate.brightness != model_.brightness ||
        candidate.fontId != model_.fontId ||
        candidate.matrixRotation != model_.matrixRotation ||
        candidate.autoRotateScreen != model_.autoRotateScreen;

    if (!settingsChanged) {
        sendJson(200, "{\"message\":\"Settings are already up to date.\"}");
        return;
    }

    // Persist first. Do not replace the live model if NVS reports a failure.
    if (!storage_.save(candidate)) {
        sendJson(500, "{\"message\":\"Settings could not be saved to nonvolatile storage.\"}");
        return;
    }

    model_ = candidate;
    if (!model_.autoRotateScreen) {
        display_.matrix().setRotation(model_.matrixRotation);
    }
    display_.setBrightnessFromSetting(model_.brightness);
    billboard_.applySettings();
    sendJson(200, "{\"message\":\"Settings applied and saved.\"}");
    Serial.println("[WEB CONFIG] Settings applied and saved.");
}

void WebConfigServer::handleHeartbeat() {
    session_.noteBrowserHeartbeat(millis());
    sendJson(200, "{\"ok\":true}");
}

void WebConfigServer::handleExit() {
    if (!session_.isActive()) {
        sendJson(409, "{\"message\":\"Configuration session is not active.\"}");
        return;
    }
    sendJson(200, "{\"message\":\"Exit accepted.\"}");
    session_.requestExit(millis());
}
