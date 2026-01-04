#ifndef MOCK_SLEEP_HQ_API_H
#define MOCK_SLEEP_HQ_API_H

#include <Arduino.h>
#include <WebServer.h>
#include "Config.h"
#include "UploadStateManager.h"
#include "TimeBudgetManager.h"
#include "ScheduleManager.h"
#include "WiFiManager.h"

class MockSleepHQAPI {
private:
    WebServer* server;
    Config* config;
    
    // Request handlers
    void handleRoot();
    void handleTriggerUpload();
    void handleLogs();
    void handleNotFound();
    
    // Helper methods
    String getUptimeString();
    String getCurrentTimeString();
    int getPendingFilesCount();
    int getPendingFoldersCount();
    String escapeJson(const String& str);

public:
    MockSleepHQAPI(Config* cfg, UploadStateManager* state,
                  TimeBudgetManager* budget, ScheduleManager* schedule, 
                  WiFiManager* wifi = nullptr, CPAPMonitor* monitor = nullptr);
    ~MockSleepHQAPI();
    
    bool begin();
    void handleClient();
    
    // Update manager references (needed after uploader recreation)
    void updateManagers(UploadStateManager* state, TimeBudgetManager* budget, ScheduleManager* schedule);
    void setWiFiManager(WiFiManager* wifi);
    
#ifdef ENABLE_OTA_UPDATES
    // OTA manager access
    void setOTAManager(OTAManager* ota);
#endif
};

#endif // MOCK_SLEEP_HQ_API_H
