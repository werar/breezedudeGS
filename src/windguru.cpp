#include "windguru.h"

Windguru::Windguru() {
    _uid = "";
    _password = "";
    _enabled = false;
    _lastUpload = 0;
}

bool Windguru::begin(String uid, String password) {
    _uid = uid;
    _password = password;

    if (_uid.length() == 0 || _password.length() == 0) {
        Serial.println("Windguru: UID or password not set, disabling uploads");
        _enabled = false;
        return false;
    }

    _enabled = true;
    Serial.println("Windguru: Initialized successfully");
    return true;
}

void Windguru::end(void) {
    _http.end();
}

void Windguru::setEnabled(bool enabled) {
    _enabled = enabled;
}

String Windguru::generateSalt() {
    // Generate salt in format: YYYYMMDDHHmmss
    time_t now = time(nullptr);
    struct tm timeinfo;
    gmtime_r(&now, &timeinfo);

    char salt[15];
    sprintf(salt, "%04d%02d%02d%02d%02d%02d",
            timeinfo.tm_year + 1900,
            timeinfo.tm_mon + 1,
            timeinfo.tm_mday,
            timeinfo.tm_hour,
            timeinfo.tm_min,
            timeinfo.tm_sec);

    return String(salt);
}

String Windguru::calculateHash(String salt, String uid, String password) {
    // Hash = MD5(salt + uid + password)
    String combined = salt + uid + password;

    MD5Builder md5;
    md5.begin();
    md5.add(combined);
    md5.calculate();

    return md5.toString();
}

float Windguru::kmhToKnots(float kmh) {
    return kmh * 0.539957;
}

void Windguru::clearStations() {
    _stations.clear();
}

void Windguru::addStation(String fanetDevId, String uid, String password) {
    WindguruStationData station;
    station.uid = uid;
    station.password = password;
    station.lastUpload = 0;
    station.enabled = true;
    _stations[fanetDevId] = station;
    Serial.printf("Windguru: Added station mapping %s -> %s\n", fanetDevId.c_str(), uid.c_str());
}

String Windguru::buildUploadURL(weatherData *wData, String uid, String password) {
    String salt = generateSalt();
    String hash = calculateHash(salt, uid, password);

    String url = String(WINDGURU_API_URL);
    url += "?uid=" + uid;
    url += "&salt=" + salt;
    url += "&hash=" + hash;

    // Add timestamp (use unixtime from weather data)
    url += "&unixtime=" + String(wData->timestamp);

    // Wind data (convert km/h to knots)
    if (wData->bWind) {
        url += "&wind_avg=" + String(kmhToKnots(wData->wSpeed), 1);
        url += "&wind_max=" + String(kmhToKnots(wData->wGust), 1);
        url += "&wind_direction=" + String((int)wData->wHeading);
    }

    // Temperature (already in Celsius)
    if (wData->bTemp) {
        url += "&temperature=" + String(wData->temp, 1);
    }

    // Humidity
    if (wData->bHumidity) {
        url += "&rh=" + String((int)wData->Humidity);
    }

    // Barometric pressure (already in hPa)
    if (wData->bBaro) {
        url += "&mslp=" + String(wData->Baro, 1);
    }

    // Rain data (if available)
    if (wData->bRain) {
        url += "&precip=" + String(wData->rain1h, 2);
    }

    return url;
}

bool Windguru::uploadToWindguru(weatherData *wData, String uid, String password, uint32_t &lastUpload) {
    // Check upload interval
    uint32_t now = millis();
    if ((now - lastUpload) < WINDGURU_UPLOAD_INTERVAL) {
        return false; // Not time to upload yet for this station
    }

    // Check if data is too old (older than 2 hours = 7200 seconds)
    time_t currentTime = time(nullptr);
    if ((currentTime - wData->timestamp) > 7200) {
        Serial.printf("Windguru: Data too old (>2 hours) for %s, skipping upload\n", wData->devId.c_str());
        return false;
    }

    String url = buildUploadURL(wData, uid, password);

    Serial.printf("Windguru: Uploading %s to %s\n", wData->devId.c_str(), uid.c_str());

    _http.begin(url);
    int httpCode = _http.GET();

    if (httpCode > 0) {
        String payload = _http.getString();
        Serial.printf("Windguru: HTTP response code: %d\n", httpCode);
        Serial.print("Windguru: Response: ");
        Serial.println(payload);

        if (httpCode == 200) {
            lastUpload = now;
            Serial.printf("Windguru: Upload successful for %s\n", wData->devId.c_str());
            _http.end();
            return true;
        }
    } else {
        Serial.printf("Windguru: HTTP request failed for %s, error: %s\n", wData->devId.c_str(), _http.errorToString(httpCode).c_str());
    }

    _http.end();
    return false;
}

bool Windguru::sendWeatherData(weatherData *wData) {
    if (!_enabled) {
        return false;
    }

    // Legacy single-station mode
    return uploadToWindguru(wData, _uid, _password, _lastUpload);
}

bool Windguru::sendWeatherDataMulti(weatherData *wData) {
    if (!_enabled) {
        return false;
    }

    // Check if we have a mapping for this FANET device
    auto it = _stations.find(wData->devId);
    if (it == _stations.end()) {
        // No mapping found, try legacy single-station mode if configured
        if (_uid.length() > 0 && _password.length() > 0) {
            return uploadToWindguru(wData, _uid, _password, _lastUpload);
        }
        return false;
    }

    WindguruStationData &station = it->second;
    if (!station.enabled) {
        return false;
    }

    return uploadToWindguru(wData, station.uid, station.password, station.lastUpload);
}

void Windguru::run(bool bNetworkOk) {
    // This method can be used for periodic tasks if needed
    // Currently, uploads are triggered by sendWeatherData() calls
    if (!bNetworkOk) {
        // Network not available, nothing to do
        return;
    }
}
