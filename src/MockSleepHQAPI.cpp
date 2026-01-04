#include "MockSleepHQAPI.h"
#include "Logger.h"
#include <time.h>

// Constructor
MockSleepHQAPI::MockSleepHQAPI(Config* cfg, UploadStateManager* state,
                             TimeBudgetManager* budget, ScheduleManager* schedule, 
                             WiFiManager* wifi, CPAPMonitor* monitor)
    : server(nullptr),
      config(cfg),
      stateManager(state),
      budgetManager(budget),
      scheduleManager(schedule),
      wifiManager(wifi),
      cpapMonitor(monitor)
#ifdef ENABLE_OTA_UPDATES
      , otaManager(nullptr)
#endif
{
}

// Destructor
MockSleepHQAPI::~MockSleepHQAPI() {
    if (server) {
        server->stop();
        delete server;
    }
}

// Initialize and start the web server
bool MockSleepHQAPI::begin() {
    LOG("[TestWebServer] Initializing web server on port 80...");
    
    server = new WebServer(80);
    
    // Register request handlers
    server->on("/", [this]() { this->handleRoot(); });
    server->on("/trigger-upload", [this]() { this->handleTriggerUpload(); });
    server->on("/scan-now", [this]() { this->handleScanNow(); });
    server->on("/status", [this]() { this->handleStatus(); });
    server->on("/reset-state", [this]() { this->handleResetState(); });
    server->on("/config", [this]() { this->handleConfig(); });
    server->on("/logs", [this]() { this->handleLogs(); });
    
#ifdef ENABLE_OTA_UPDATES
    // OTA handlers
    server->on("/ota", [this]() { this->handleOTAPage(); });
    server->on("/ota-upload", HTTP_POST, 
               [this]() { this->handleOTAUploadComplete(); },
               [this]() { this->handleOTAUpload(); });
    server->on("/ota-url", HTTP_POST, [this]() { this->handleOTAURL(); });
#endif
    
    // Handle common browser requests silently
    server->on("/favicon.ico", [this]() { 
        // Return empty 204 No Content with proper content type
        server->send(204, "text/plain", ""); 
    });
    
    server->onNotFound([this]() { this->handleNotFound(); });
    
    // Start the server
    server->begin();
    
    LOG("[TestWebServer] Web server started successfully");
    LOG("[TestWebServer] Available endpoints:");
    LOG("[TestWebServer]   GET /              - Status page (HTML)");
    LOG("[TestWebServer]   GET /trigger-upload - Force immediate upload");
    LOG("[TestWebServer]   GET /scan-now      - Scan SD card for pending folders");
    LOG("[TestWebServer]   GET /status        - Status information (JSON)");
    LOG("[TestWebServer]   GET /reset-state   - Clear upload state");
    LOG("[TestWebServer]   GET /config        - Display configuration");
    LOG("[TestWebServer]   GET /logs          - Retrieve system logs (JSON)");
    
    return true;
}

// Process incoming HTTP requests
void MockSleepHQAPI::handleClient() {
    if (server) {
        server->handleClient();
    }
}

// GET / - HTML status page
void MockSleepHQAPI::handleRoot() {
    String html = "<!DOCTYPE html><html><head>";

    
    server->send(200, "text/html", html);
}

// GET /trigger-upload - Force immediate upload
void TestWebServer::handleTriggerUpload() {
    LOG("[TestWebServer] Upload trigger requested via web interface");
    
    // Set global trigger flag
    g_triggerUploadFlag = true;
    
    // Add CORS headers
    server->sendHeader("Access-Control-Allow-Origin", "*");
    server->sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
    server->sendHeader("Access-Control-Allow-Headers", "Content-Type");
    
    String response = "{\"status\":\"success\",\"message\":\"Upload triggered. Check serial output for progress.\"}";
    server->send(200, "application/json", response);
}

// GET /scan-now - Scan SD card for pending folders
void TestWebServer::handleScanNow() {
    LOG("[TestWebServer] SD card scan requested via web interface");
    
    // Set global scan flag
    g_scanNowFlag = true;
    
    // Add CORS headers
    server->sendHeader("Access-Control-Allow-Origin", "*");
    server->sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
    server->sendHeader("Access-Control-Allow-Headers", "Content-Type");
    
    String response = "{\"status\":\"success\",\"message\":\"SD card scan triggered. Refresh page to see updated folder counts.\"}";
    server->send(200, "application/json", response);
}


// Handle 404 errors
void TestWebServer::handleNotFound() {
    String uri = server->uri();
    
    // Silently handle common browser requests that we don't care about
    if (uri == "/favicon.ico" || uri == "/apple-touch-icon.png" || 
        uri == "/apple-touch-icon-precomposed.png" || uri == "/robots.txt") {
        server->send(404, "text/plain", "Not found");
        return;
    }
    
    // Log unexpected 404s
    LOG_DEBUGF("[TestWebServer] 404 Not Found: %s", uri.c_str());
    
    String message = "{\"status\":\"error\",\"message\":\"Endpoint not found\",\"path\":\"" + uri + "\"}";
    server->send(404, "application/json", message);
}

// Helper: Get uptime as formatted string
String TestWebServer::getUptimeString() {
    unsigned long seconds = millis() / 1000;
    unsigned long minutes = seconds / 60;
    unsigned long hours = minutes / 60;
    unsigned long days = hours / 24;
    
    String uptime = "";
    if (days > 0) {
        uptime += String(days) + "d ";
    }
    uptime += String(hours % 24) + "h ";
    uptime += String(minutes % 60) + "m ";
    uptime += String(seconds % 60) + "s";
    
    return uptime;
}

// Helper: Get current time as formatted string
String TestWebServer::getCurrentTimeString() {
    time_t now;
    time(&now);
    
    if (now < 1000000000) {
        return "Not synchronized";
    }
    
    struct tm timeinfo;
    localtime_r(&now, &timeinfo);
    
    char buffer[64];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    
    return String(buffer);
}

// GET /logs - Retrieve system logs from circular buffer
void TestWebServer::handleLogs() {
    // Add CORS headers for cross-origin access
    server->sendHeader("Access-Control-Allow-Origin", "*");
    server->sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
    server->sendHeader("Access-Control-Allow-Headers", "Content-Type");
    
    // Retrieve logs from Logger
    Logger::LogData logData = Logger::getInstance().retrieveLogs();
    
    // Build JSON response
    String json = "{";
    json += "\"status\":\"success\",";
    json += "\"logs\":\"" + escapeJson(logData.content) + "\",";
    json += "\"bytes_lost\":" + String(logData.bytesLost) + ",";
    json += "\"bytes_returned\":" + String(logData.content.length()) + ",";
    json += "\"timestamp\":\"" + getCurrentTimeString() + "\"";
    json += "}";
    
    server->send(200, "application/json", json);
}

// Set WiFi manager reference
void TestWebServer::setWiFiManager(WiFiManager* wifi) {
    wifiManager = wifi;
}

// Helper: Escape special characters for JSON string
String TestWebServer::escapeJson(const String& str) {
    String escaped = "";
    escaped.reserve(str.length() + 20);  // Reserve extra space for escape sequences
    
    for (size_t i = 0; i < str.length(); i++) {
        char c = str.charAt(i);
        switch (c) {
            case '"':
                escaped += "\\\"";
                break;
            case '\\':
                escaped += "\\\\";
                break;
            case '\b':
                escaped += "\\b";
                break;
            case '\f':
                escaped += "\\f";
                break;
            case '\n':
                escaped += "\\n";
                break;
            case '\r':
                escaped += "\\r";
                break;
            case '\t':
                escaped += "\\t";
                break;
            default:
                // Handle control characters (0x00-0x1F)
                if (c >= 0 && c < 0x20) {
                    char buf[7];
                    snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
                    escaped += buf;
                } else {
                    escaped += c;
                }
                break;
        }
    }
    
    return escaped;
}

// POST /ota-upload - Handle firmware file upload
void TestWebServer::handleOTAUpload() {
    static bool uploadError = false;
    static bool successResponseSent = false;
    static unsigned long lastUploadAttempt = 0;
    
    LOG_DEBUG("[OTA] handleOTAUpload() called");
    
    if (!otaManager) {
        LOG_ERROR("[OTA] OTA manager not initialized");
        server->send(500, "application/json", "{\"success\":false,\"message\":\"OTA manager not initialized\"}");
        return;
    }
    
    HTTPUpload& upload = server->upload();
    LOG_DEBUGF("[OTA] Upload status: %d", upload.status);
    
    if (upload.status == UPLOAD_FILE_START) {
        LOG_DEBUGF("[OTA] UPLOAD_FILE_START - filename: %s, totalSize: %u", upload.filename.c_str(), upload.totalSize);
        
        // Only check for "already in progress" during START phase
        if (otaManager->isUpdateInProgress()) {
            LOG_ERROR("[OTA] Update already in progress");
            server->send(400, "application/json", "{\"success\":false,\"message\":\"Update already in progress\"}");
            return;
        }
        
        // Prevent rapid repeated calls (debounce)
        unsigned long now = millis();
        if (now - lastUploadAttempt < 1000) {  // 1 second debounce
            LOG_WARN("[OTA] Upload attempt too soon, ignoring");
            server->send(429, "application/json", "{\"success\":false,\"message\":\"Too many requests\"}");
            return;
        }
        lastUploadAttempt = now;
        
        uploadError = false;
        successResponseSent = false;
        
        if (upload.totalSize == 0) {
            LOG_WARN("[OTA] Total size is 0, using chunked upload mode");
        }
        
        if (!otaManager->startUpdate(upload.totalSize)) {
            LOG_ERROR("[OTA] Failed to start update");
            uploadError = true;
            return;
        }
        
        LOG_DEBUG("[OTA] Update started successfully");
        
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        LOG_DEBUGF("[OTA] UPLOAD_FILE_WRITE - currentSize: %u, uploadError: %s", 
                   upload.currentSize, uploadError ? "true" : "false");
        
        if (!uploadError && !otaManager->writeChunk(upload.buf, upload.currentSize)) {
            LOG_ERROR("[OTA] Failed to write chunk");
            uploadError = true;
            return;
        }
        
    } else if (upload.status == UPLOAD_FILE_END) {
        LOG_DEBUGF("[OTA] UPLOAD_FILE_END - totalSize: %u, uploadError: %s", 
                   upload.totalSize, uploadError ? "true" : "false");
        
        if (uploadError) {
            LOG_ERROR("[OTA] Upload failed due to previous errors");
            otaManager->abortUpdate();
            // Don't send response here, handleOTAUploadComplete will handle it
            return;
        }
        
        if (otaManager->finishUpdate()) {
            LOG("[OTA] Update completed successfully, restarting...");
            // Send success response before restarting
            server->send(200, "application/json", "{\"success\":true,\"message\":\"Update completed! Device will restart in 3 seconds.\"}");
            successResponseSent = true;
            
            // Restart after a short delay
            delay(3000);
            ESP.restart();
        } else {
            LOG_ERROR("[OTA] Failed to finish update");
            // Don't send response here, handleOTAUploadComplete will handle it
        }
        
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        LOG_WARN("[OTA] UPLOAD_FILE_ABORTED");
        otaManager->abortUpdate();
        uploadError = true;
        // Don't send response here, handleOTAUploadComplete will handle it
    } else {
        LOG_DEBUGF("[OTA] Unknown upload status: %d", upload.status);
    }
}

// POST /ota-upload - Handle completion of firmware file upload
void TestWebServer::handleOTAUploadComplete() {
    LOG_DEBUG("[OTA] handleOTAUploadComplete() called");
    
    if (!otaManager) {
        LOG_ERROR("[OTA] OTA manager not initialized");
        server->send(500, "application/json", "{\"success\":false,\"message\":\"OTA manager not initialized\"}");
        return;
    }
    
    // This is called after the upload is complete
    // The actual upload processing happens in handleOTAUpload()
    // Here we just send the final response if one hasn't been sent already
    
    // Check if there was an error during upload
    String error = otaManager->getLastError();
    if (!error.isEmpty()) {
        LOG_ERROR("[OTA] Upload completed with error");
        server->send(500, "application/json", "{\"success\":false,\"message\":\"Upload failed: " + error + "\"}");
    } else {
        // If we reach here and there's no error, it means the update was successful
        // but the device hasn't restarted yet (which shouldn't normally happen)
        LOG_DEBUG("[OTA] Upload completed successfully");
        server->send(200, "application/json", "{\"success\":true,\"message\":\"Upload completed successfully! Device will restart shortly.\"}");
    }
}

// POST /ota-url - Handle firmware download from URL
void TestWebServer::handleOTAURL() {
    if (!otaManager) {
        server->send(500, "application/json", "{\"success\":false,\"message\":\"OTA manager not initialized\"}");
        return;
    }
    
    if (otaManager->isUpdateInProgress()) {
        server->send(400, "application/json", "{\"success\":false,\"message\":\"Update already in progress\"}");
        return;
    }
    
    if (!server->hasArg("url")) {
        server->send(400, "application/json", "{\"success\":false,\"message\":\"URL parameter required\"}");
        return;
    }
    
    String url = server->arg("url");
    LOG_DEBUGF("[OTA] Starting download from URL: %s", url.c_str());
    
    if (otaManager->updateFromURL(url)) {
        LOG("[OTA] Update completed successfully, restarting...");
        server->send(200, "application/json", "{\"success\":true,\"message\":\"Update completed! Device will restart in 3 seconds.\"}");
        
        // Restart after a short delay
        delay(3000);
        ESP.restart();
    } else {
        LOG_ERROR("[OTA] Failed to update from URL");
        String error = otaManager->getLastError();
        server->send(500, "application/json", "{\"success\":false,\"message\":\"Update failed: " + error + "\"}");
    }
}
