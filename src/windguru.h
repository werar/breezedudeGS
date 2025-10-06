#ifndef __WINDGURU_H__
#define __WINDGURU_H__

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include "types.h"
#include <MD5Builder.h>

#define WINDGURU_UPLOAD_INTERVAL 60000ul  // Upload every 60 seconds (recommended minimum)

class Windguru {
public:
    Windguru();
    bool begin(String uid, String password);
    void end(void);
    void run(bool bNetworkOk);
    bool sendWeatherData(weatherData *wData);
    void setEnabled(bool enabled);
    bool isEnabled() { return _enabled; }

private:
    String generateSalt();
    String calculateHash(String salt, String uid, String password);
    String buildUploadURL(weatherData *wData);
    float kmhToKnots(float kmh);

    String _uid;
    String _password;
    bool _enabled;
    uint32_t _lastUpload;
    HTTPClient _http;

    const char* WINDGURU_API_URL = "http://www.windguru.cz/upload/api.php";
};

#endif
