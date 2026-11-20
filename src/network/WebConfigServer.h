#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include "DeviceConfigSession.h"
#include "../model/BillboardModel.h"
#include "../storage/SettingsPrefStorage.h"
#include "../billboard/Billboard.h"
#include "../display/MatrixDisplay.h"

class WebConfigServer {
public:
    WebConfigServer(DeviceConfigSession& session,
                    BillboardModel& model,
                    SettingsPrefStorage& storage,
                    Billboard& billboard,
                    MatrixDisplay& display);

    bool begin();
    bool start(uint32_t now);
    void update(uint32_t now);
    void stop();
    bool isActive() const { return active_; }

private:
    WebServer server_;
    DeviceConfigSession& session_;
    BillboardModel& model_;
    SettingsPrefStorage& storage_;
    Billboard& billboard_;
    MatrixDisplay& display_;
    bool routesBound_ = false;
    bool active_ = false;
    uint32_t lastSessionUpdateAt_ = 0;

    void bindRoutes();
    void handleRoot();
    void handleGetSettings();
    void handleApply();
    void handleHeartbeat();
    void handleExit();
    void sendJson(int status, const String& body);
    static String jsonEscape(const String& value);
    bool parseIntegerArg(const char* name, int minValue, int maxValue, int& value);
    bool isValidColor(const String& value) const;
};
