#include "SleepHQUploader.h"
#include "Logger.h"

#ifdef ENABLE_SLEEPHQ_UPLOAD

// TODO: Implementation pending
// This is a placeholder for future SleepHQ direct upload support

SleepHQUploader::SleepHQUploader(const String& clientUID, const String& clientSecret, const String& deviceID)
    : clientUID(clientUID), clientSecret(clientSecret), deviceID(deviceID), accessToken(nullptr), accessTokenExpiresAt(0), apiEndpoint("https://sleephq.com/") {
}

SleepHQUploader::~SleepHQUploader() {
    end();
}

void SleepHQUploader::configureHTTP(HTTPClient client) {
    http.setTimeout(30000);  // 30 second timeout

    // Add user agent and connection details for better compatibility
    http.addHeader("User-Agent", "ESP32-OTA-Updater/1.0");
    http.addHeader("accept", "application/vnd.api+json");
    if (isConnected()) {
        http.addHeader("authorization", "Bearer " + urlEncode(accessToken));
    }
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
}

void SleepHQUploader::logHTTPError(int httpCode) {
    LOG_ERROR("[SleepHQ] HTTP request failed");
    LOG_DEBUGF("[SleepHQ] HTTP code: %d", httpCode);

    // Provide more detailed error information
    String errorMsg = "Unknown error";
    switch (httpCode) {
        case HTTPC_ERROR_CONNECTION_REFUSED:
            errorMsg = "Connection refused";
            break;
        case HTTPC_ERROR_SEND_HEADER_FAILED:
            errorMsg = "Send header failed";
            break;
        case HTTPC_ERROR_SEND_PAYLOAD_FAILED:
            errorMsg = "Send payload failed";
            break;
        case HTTPC_ERROR_NOT_CONNECTED:
            errorMsg = "Not connected";
            break;
        case HTTPC_ERROR_CONNECTION_LOST:
            errorMsg = "Connection lost";
            break;
        case HTTPC_ERROR_NO_STREAM:
            errorMsg = "No stream";
            break;
        case HTTPC_ERROR_NO_HTTP_SERVER:
            errorMsg = "No HTTP server";
            break;
        case HTTPC_ERROR_TOO_LESS_RAM:
            errorMsg = "Too less RAM";
            break;
        case HTTPC_ERROR_ENCODING:
            errorMsg = "Encoding error";
            break;
        case HTTPC_ERROR_STREAM_WRITE:
            errorMsg = "Stream write error";
            break;
        case HTTPC_ERROR_READ_TIMEOUT:
            errorMsg = "Read timeout";
            break;
        default:
            if (httpCode > 0) {
                errorMsg = "HTTP " + String(httpCode);
            } else {
                errorMsg = "Network error " + String(httpCode);
            }
            break;
    }

    LOG_DEBUGF("[SleepHQ] Error details: %s", errorMsg.c_str());
}

bool SleepHQUploader::authenticate() {
    HTTPClient http;
    int httpCode = 0;
    int contentLength = 0;

    // Get access token
    LOG("[SleepHQ] Fetching OAuth access token");
    http.begin(apiEndpoint + "oauth/token");
    configureHTTP(http);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");

    httpCode = http.POST(
        "client_id=" + urlEncode(clientUID) +
        "&client_secret=" + urlEncode(clientSecret) +
        "&grant_type=password" +
        "&scope=read write"
    );
    if (httpCode != HTTP_CODE_OK) {
        logHTTPError(httpCode);
        http.end();
    } else if ((contentLength = http.getSize()) <= 0) {
        LOG_ERROR("[SleepHQ] Invalid content length");
        http.end();
    } else {
        JsonDocument oauthJson;
        DeserializationError jsonError = deserializeJson(oauthJson, http.getString());
        http.end();
        if (error) {

            return false;
        } else {
            int expiresIn = oauthJson["expires_in"];
            accessTokenExpiresAt = millis() + expiresIn;
            LOGF("[SleepHQ] Fetched access token; expires in %is", expiresIn);
            accessToken = oauthJson["access_token"];
            LOG_DEBUGF("[SleepHQ] accessToken=%s", accessToken);
        }
    }

    // Fetch team ID
    LOG("[SleepHQ] Fetching Team ID");
    http.begin(apiEndpoint + "api/v1/teams?page=1&per_page=100");
    configureHTTP(http);
    httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
        logHTTPError(httpCode);
        http.end();
    } else if ((contentLength = http.getSize()) <= 0) {
        LOG_ERROR("[SleepHQ] Invalid content length");
        http.end();
    } else {
        JsonDocument teamJson;
        DeserializationError jsonError = deserializeJson(teamJson, http.getString());
        http.end();
        if (error) {

            return false;
        } else {
            JsonArray teams = teamJson["data"];
            teamID = nullptr;
            for (JsonObject team : teams) {
                if (team["attributes"]["teams_type"] == "patient") {
                    LOGF("[SleepHQ] Found team with type 'patient'; selecting '%s'", team["name"].c_str());
                    teamID = team["id"];
                    break;
                }
            }
            if (teamID == nullptr) {
                LOG_ERROR("[SleepHQ] Unable to find team with type 'patient'");
                return false;
            }
        }
    }

    return true;
}

void SleepHQUploader::disconnect() {
    accessToken = nullptr;
    accessTokenExpiresAt = 0;
    teamID = nullptr;
}

bool SleepHQUploader::begin() {
    LOG("[SleepHQ] ERROR: SleepHQ uploader not yet implemented");
    LOG("[SleepHQ] Please use SMB upload or wait for SleepHQ implementation");
    return false;
}

void SleepHQUploader::end() {
    disconnect();
}

bool SleepHQUploader::isConnected() const {
    return accessToken &&
      !accessToken.isEmpty() &&
      millis() < accessTokenExpiresAt + 600;
}

bool SleepHQUploader::upload(const String& localPath, const String& remotePath, 
                             fs::FS &sd, unsigned long& bytesTransferred) {
    bytesTransferred = 0;
    LOG("[SleepHQ] ERROR: SleepHQ uploader not yet implemented");
    LOG("[SleepHQ] Please use SMB upload or wait for SleepHQ implementation");
    return false;
}

#endif // ENABLE_SLEEPHQ_UPLOAD
