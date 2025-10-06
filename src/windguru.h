#ifndef __WINDGURU_H__
#define __WINDGURU_H__

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include "types.h"
#include <MD5Builder.h>
#include <map>

#define WINDGURU_UPLOAD_INTERVAL 60000ul  // Upload every 60 seconds (recommended minimum)

struct WindguruStationData {
    String uid;
    String password;
    uint32_t lastUpload;
    bool enabled;
};

class Windguru {
public:
    Windguru();
    bool begin(String uid, String password);  // Legacy single station mode
    void end(void);
    void run(bool bNetworkOk);
    bool sendWeatherData(weatherData *wData);
    void setEnabled(bool enabled);
    bool isEnabled() { return _enabled; }

    // Multi-station support
    void clearStations();
    void addStation(String fanetDevId, String uid, String password);
    bool sendWeatherDataMulti(weatherData *wData);

private:
    String generateSalt();
    String calculateHash(String salt, String uid, String password);
    String buildUploadURL(weatherData *wData, String uid, String password);
    float kmhToKnots(float kmh);
    bool uploadToWindguru(weatherData *wData, String uid, String password, uint32_t &lastUpload);

    String _uid;
    String _password;
    bool _enabled;
    uint32_t _lastUpload;
    HTTPClient _http;

    // Multi-station map: FANET Device ID -> Windguru credentials
    std::map<String, WindguruStationData> _stations;

    const char* WINDGURU_API_URL = "http://www.windguru.cz/upload/api.php";
};

#endif
