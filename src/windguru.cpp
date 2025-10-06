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

String Windguru::buildUploadURL(weatherData *wData) {
    String salt = generateSalt();
    String hash = calculateHash(salt, _uid, _password);

    String url = String(WINDGURU_API_URL);
    url += "?uid=" + _uid;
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

bool Windguru::sendWeatherData(weatherData *wData) {
    if (!_enabled) {
        return false;
    }

    // Check upload interval
    uint32_t now = millis();
    if ((now - _lastUpload) < WINDGURU_UPLOAD_INTERVAL) {
        return false; // Not time to upload yet
    }

    // Check if data is too old (older than 2 hours = 7200 seconds)
    time_t currentTime = time(nullptr);
    if ((currentTime - wData->timestamp) > 7200) {
        Serial.println("Windguru: Data too old (>2 hours), skipping upload");
        return false;
    }

    String url = buildUploadURL(wData);

    Serial.print("Windguru: Uploading to ");
    Serial.println(url);

    _http.begin(url);
    int httpCode = _http.GET();

    if (httpCode > 0) {
        String payload = _http.getString();
        Serial.printf("Windguru: HTTP response code: %d\n", httpCode);
        Serial.print("Windguru: Response: ");
        Serial.println(payload);

        if (httpCode == 200) {
            _lastUpload = now;
            Serial.println("Windguru: Upload successful");
            _http.end();
            return true;
        }
    } else {
        Serial.printf("Windguru: HTTP request failed, error: %s\n", _http.errorToString(httpCode).c_str());
    }

    _http.end();
    return false;
}

void Windguru::run(bool bNetworkOk) {
    // This method can be used for periodic tasks if needed
    // Currently, uploads are triggered by sendWeatherData() calls
    if (!bNetworkOk) {
        // Network not available, nothing to do
        return;
    }
}
