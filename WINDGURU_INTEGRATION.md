# Windguru Integration

This document describes the Windguru weather station upload integration added to the BreezeDude Ground Station.

## Overview

The Windguru integration allows automatic upload of received FANET weather station data to Windguru (https://windguru.cz), a popular wind forecasting and weather data platform.

## Features

- **Automatic Weather Data Upload**: Receives FANET weather packets and forwards them to Windguru
- **Configurable Upload Interval**: Uploads every 60 seconds (configurable in `windguru.h`)
- **MD5 Authentication**: Secure authentication using MD5 hash
- **Data Validation**: Rejects data older than 2 hours (Windguru requirement)
- **Comprehensive Weather Parameters**:
  - Wind speed (average and gusts) - converted from km/h to knots
  - Wind direction
  - Temperature (Celsius)
  - Humidity (%)
  - Barometric pressure (hPa)
  - Rain data (if available)

## Setup Instructions

### 1. Register Your Station

1. Go to https://stations.windguru.cz/register.php?id_type=16
2. Choose "Other (upload API)" as station type
3. Note your **Station UID** and **Password**

### 2. Configure Ground Station

Via the web interface:
1. Connect to your ground station's web interface (default AP: `BD-Groundstation`)
2. Open the **Settings** section
3. Check the box **"Send weather data to Windguru"**
4. Enter your **Windguru Station UID**
5. Enter your **Windguru Password**
6. Click **Save Settings**
7. Verify upload status in serial monitor or device logs

### 3. Configuration Settings

Add to your settings:

```cpp
settings.sendWindguru = true;  // Enable Windguru uploads
strcpy(settings.windguruUID, "your_station_uid");
strcpy(settings.windguruPassword, "your_password");
```

## Files Added/Modified

### New Files
- `src/windguru.h` - Windguru class definition
- `src/windguru.cpp` - Windguru implementation

### Modified Files
- `src/types.h` - Added Windguru settings to Settings struct
- `src/main.cpp` - Integrated Windguru object and upload calls
- `src/ws.h` - Added Windguru settings to web interface handlers
- `src/aprs.cpp` - Fixed APRS beacon symbol (from I& to /R for receiver)

## API Details

### Windguru Upload API

- **Endpoint**: `http://www.windguru.cz/upload/api.php`
- **Method**: HTTP GET with query parameters
- **Authentication**: MD5(salt + uid + password)
- **Upload Frequency**: Minimum 60 seconds between uploads
- **Data Age Limit**: Maximum 2 hours old

### Parameters Sent

- `uid`: Station identifier
- `salt`: Timestamp in format YYYYMMDDHHmmss
- `hash`: MD5 authentication hash
- `unixtime`: Measurement timestamp
- `wind_avg`: Average wind speed (knots)
- `wind_max`: Maximum wind gust (knots)
- `wind_direction`: Wind direction (degrees)
- `temperature`: Temperature (°C)
- `rh`: Relative humidity (%)
- `mslp`: Mean sea level pressure (hPa)
- `precip`: Precipitation (mm)

## Usage

Once configured, the ground station will automatically:

1. Receive FANET weather packets via LoRa
2. Store weather data internally
3. Upload to Windguru every 60 seconds (if WiFi connected)
4. Log upload status to serial console

## Monitoring

Check serial output for Windguru activity:

```
Windguru: Uploading to http://www.windguru.cz/upload/api.php?...
Windguru: HTTP response code: 200
Windguru: Response: OK
Windguru: Upload successful
```

## Troubleshooting

### "Data too old (>2 hours)"
- Weather data timestamp is too old for Windguru
- Ensure system time is synchronized via NTP
- Check FANET sensor is transmitting recent data

### "HTTP request failed"
- Check WiFi connection
- Verify Windguru server is accessible
- Check firewall settings

### "Upload not happening"
- Verify `sendWindguru` is enabled in settings
- Check UID and password are correct
- Ensure weather data is being received (check web interface)

## Implementation Notes

- Uploads only occur when WiFi is connected
- Duplicate data is filtered (3-second minimum between uploads per sensor)
- Wind speeds are converted from km/h (FANET) to knots (Windguru)
- Timestamps use Unix epoch time from ESP32 RTC
- MD5 hashing uses ESP32's built-in MD5Builder class

## References

- Windguru API Documentation: https://stations.windguru.cz/upload_api.php
- Windguru Station Registration: https://stations.windguru.cz/register.php?id_type=16
- FANET Protocol: https://github.com/3s1d/fanet-stm32

## Version History

- **v0.3** (2025-01-06): Initial Windguru integration
  - Added windguru.h/windguru.cpp
  - Added settings configuration
  - Integrated with main weather data flow
  - Fixed APRS beacon symbol issue
