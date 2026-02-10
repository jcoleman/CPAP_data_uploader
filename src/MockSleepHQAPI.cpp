#include "MockSleepHQAPI.h"
#include "Logger.h"
#include <time.h>

// Constructor
MockSleepHQAPI::MockSleepHQAPI(Config* cfg)
    : server(nullptr),
      config(cfg)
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
    
    // Handle common browser requests silently
    server->on("/favicon.ico", [this]() { 
        // Return empty 204 No Content with proper content type
        server->send(204, "text/plain", ""); 
    });
    
    server->onNotFound([this]() { this->handleNotFound(); });
    
    // Start the server
    server->begin();
    
    LOG("[MockSleepHQAPI] Web server started successfully");
    LOG("[MockSleepHQAPI] Available endpoints:");
    LOG("[MockSleepHQAPI]   GET /              - Status page (HTML)");
    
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

// POST/oauth/token - Generate fake OAuth access token
void MockSleepHQAPI::handleOAuthToken() {
    LOG("[MockSleepHQAPI] OAuth Token requested");

		/*
		 * From the documentation, the request:
     *
     * curl POST "https://sleephq.com/oauth/token" \
     *   -d "client_id=my-client-id" \
     *   -d "client_secret=my-client-secret" \
     *   -d "grant_type=password" \
     *   -d "scope=read write delete"
     *
     * results in this response:
     *
		 * {
     *   "access_token": "my-access-token",
     *   "token_type": "Bearer",
     *   "expires_in": 7200,
     *   "refresh_token": "an-invalid-refresh-token",
     *   "scope": "read write delete",
     *   "created_at": 1752817725
     * }
     */

    // defaults to read if no scope is givena
    if (!server->hasArg("grant_type")) {
        server->send(400, "application/json", "{\"error\":\"invalid_request\",\"error_description\":\"Missing required parameter: grant_type.\"}");
    } else if (!server->hasArg("client_id")) {
        server->send(400, "application/json", "{\"error\":\"invalid_request\",\"error_description\":\"Missing required parameter: client_id.\"}");
    }
    &&
				  server->hasArg("client_secret") &&
			  	server->hasArg("grant_type") &&
			  	server->hasArg("scope")) {
        String clientId = server->arg("client_id");
        String clientSecret = server->arg("client_secret");
        String grantType = server->arg("grant_type");
        String scope = server->arg("scope");

        if (grantType != "password") {
            // Error captured from live API.
            server->send(400, "application/json", "{\"error\":\"unsupported_grant_type\",\"error_description\":\"The authorization grant type is not supported by the authorization server.\"}");
        }
        if (clientId != "" || clientSecret != "") {
            // Error captured from live API.
            server->send(401, "application/json", "{\"error\":\"invalid_client\",\"error_description\":\"Client authentication failed due to unknown client, no client authentication included, or unsupported authentication method.\"}");
        }

    } else {
        server->send(400, "application/json", "{\"success\":false,\"message\":\"URL parameter required\"}");
    }
    
String response = "{\"status\":\"success\",\"message\":\"Upload triggered. Check serial output for progress.\"}";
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
