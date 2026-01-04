#ifndef SLEEPHQ_UPLOADER_H
#define SLEEPHQ_UPLOADER_H

#include <Arduino.h>
#include <FS.h>
#include <HTTPClient.h>
#include <UrlEncode.h>

#ifdef ENABLE_SLEEPHQ_UPLOAD

/**
 * SleepHQUploader - Handles direct file uploads to SleepHQ service
 * 
 * TODO: Implementation pending
 * 
 * This uploader will support direct upload to the SleepHQ cloud service
 * for CPAP data analysis and tracking.
 * 
 * Planned features:
 * - HTTPS API integration
 * - OAuth or API key authentication
 * - Automatic file format detection
 * - Metadata extraction and submission
 * - Upload progress tracking
 * - Retry logic for failed uploads
 * 
 * Requirements: 10.7
 */
class SleepHQUploader {
private:
    String apiEndpoint;    // SleepHQ API endpoint
    String clientUID;      // OAuth client id -- configured
    String clientSecret;   // OAuth client secreta -- configured
    String accessToken;    // OAuth access token -- fetched dynamically
    time_t accessTokenExpiresAt;
    // Note: No OAuth refresh token since it's not supported by SleepHQ
    String teamID;
    
    bool authenticate();
    void disconnect();

public:
    SleepHQUploader(const String& clientUID, const String& clientSecret, const String& deviceID);
    ~SleepHQUploader();
    
    bool begin();
    bool upload(const String& localPath, const String& remotePath, 
                fs::FS &sd, unsigned long& bytesTransferred);
    void end();
    bool isConnected() const;
    
    // Note: SleepHQ may not need createDirectory as it manages its own structure
};

#endif // ENABLE_SLEEPHQ_UPLOAD

#endif // SLEEPHQ_UPLOADER_H
