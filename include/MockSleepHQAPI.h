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
    void handleNotFound();
    
    // Helper methods
    String getCurrentTimeString();
    String escapeJson(const String& str);

public:
    MockSleepHQAPI(Config* cfg);
    ~MockSleepHQAPI();
    
    bool begin();
    void handleClient();
};

#endif // MOCK_SLEEP_HQ_API_H
