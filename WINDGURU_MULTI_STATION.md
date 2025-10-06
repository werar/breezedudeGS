# Windguru Multi-Station Support

## Overview

The ground station now supports uploading data from multiple FANET weather stations to Windguru, with each station having its own Windguru account credentials.

## Why Multiple Stations?

Windguru expects **one physical weather station per account**. If you're receiving data from multiple FANET weather stations (e.g., BD9590, BD9591, BD9592), each should have its own Windguru registration and upload independently.

## Features

- **Up to 10 stations** - Support for 10 concurrent FANET weather station mappings
- **Individual credentials** - Each FANET device ID maps to its own Windguru UID/password
- **Per-station rate limiting** - Each station has its own 60-second upload interval
- **Web-based management** - Easy-to-use interface for adding/editing/deleting mappings
- **Enable/disable** - Turn individual stations on/off without deleting them
- **Backward compatible** - Legacy single-station mode still works

## Setup

### Step 1: Register Each Weather Station

For each physical FANET weather station you want to upload:

1. Go to https://stations.windguru.cz/register.php?id_type=16
2. Choose "Other (upload API)" as station type
3. Fill in the station details (name, location, etc.)
4. Note the **Station UID** and **Password** for this station
5. Repeat for each weather station

### Step 2: Find FANET Device IDs

Your FANET weather stations have unique device IDs in the format `BDXXXX` (e.g., `BD9590`).

To find them:
- Check the **FANET** section on the web interface
- Look at the **Weather Stations** table
- The **ID** column shows the FANET device ID

### Step 3: Configure Station Mappings

Via the web interface:

1. Open **Settings** section
2. Enable **"Send weather data to Windguru"**
3. Click **"Manage Multiple Stations"** button
4. In the **Windguru Station Mappings** section:
   - Enter the FANET Device ID (e.g., `BD9590`)
   - Enter the Windguru Station UID
   - Enter the Windguru Password
   - Click **Add Station**
5. Repeat for each station
6. The device will automatically start uploading data

## Web Interface

### Station Mappings Table

Shows all configured stations:
- **FANET ID** - The FANET device identifier
- **Windguru UID** - The Windguru station UID
- **Password** - Masked for security
- **Enabled** - Toggle to enable/disable uploads
- **Actions** - Delete button to remove mapping

### Managing Stations

**Add a station:**
```
FANET Device ID: BD9590
Windguru UID: station123
Windguru Password: mypassword
[Add Station]
```

**Enable/Disable:**
- Use the checkbox in the **Enabled** column
- Disabled stations remain configured but don't upload

**Delete:**
- Click **Delete** button
- Confirm deletion
- Station mapping is permanently removed

## How It Works

### Upload Flow

1. Ground station receives FANET weather packet
2. Extracts FANET device ID (e.g., `BD9590`)
3. Looks up device ID in station mappings
4. If found and enabled:
   - Checks 60-second upload interval for this specific station
   - Builds Windguru API URL with station's credentials
   - Uploads data to Windguru
5. Each station uploads independently

### Rate Limiting

- Each station has its own upload timer
- Minimum 60 seconds between uploads per station
- Multiple stations can upload simultaneously
- No cross-station interference

### Fallback to Legacy Mode

If a FANET device ID is not found in mappings:
- Falls back to legacy single-station credentials (if configured)
- Uses the "Windguru Station UID" from Settings
- Useful for testing or single-station setups

## Configuration Files

Station mappings are stored in the ESP32 Preferences (NVP flash):

```cpp
struct WindguruStationConfig {
  char fanetDevId[12];       // "BD9590"
  char windguruUID[32];      // "station123"
  char windguruPassword[32]; // "password"
  bool enabled;
};
```

Maximum 10 stations (`MAX_WINDGURU_STATIONS`)

## Serial Monitor Output

When enabled, you'll see:

```
Windguru: Added station mapping BD9590 -> station123
Windguru: Uploading BD9590 to station123
Windguru: HTTP response code: 200
Windguru: Response: OK
Windguru: Upload successful for BD9590
```

## Troubleshooting

### Station not uploading

**Check:**
- Station is listed in mappings table
- Enabled checkbox is checked
- FANET device ID matches exactly (case-sensitive)
- Windguru credentials are correct
- WiFi is connected
- Data is being received (check FANET table)

### "No mapping found" error

- FANET device ID not in mappings
- Check spelling and case (e.g., `BD9590` not `bd9590`)
- Add the station via "Manage Multiple Stations"

### Uploads too frequent/slow

- Each station uploads every 60 seconds minimum
- Check `WINDGURU_UPLOAD_INTERVAL` in `windguru.h`
- Windguru may reject uploads more frequent than 60s

### Data showing on wrong Windguru station

- Verify FANET ID mapping is correct
- Each FANET ID should map to its corresponding Windguru account
- Don't reuse Windguru UIDs across multiple FANET stations

## Example Configuration

For a setup with 3 weather stations:

| FANET ID | Windguru UID | Location |
|----------|--------------|----------|
| BD9590 | takeoff_station | Takeoff (1200m) |
| BD9591 | landing_station | Landing (800m) |
| BD9592 | ridge_station | Ridge (1500m) |

Each appears on Windguru as a separate weather station at its own location.

## API Reference

### WebSocket Commands

**Get station list:**
```json
{
  "cmd": "get_windguru_stations"
}
```

**Save station:**
```json
{
  "cmd": "save_windguru_station",
  "index": 0,
  "fanetDevId": "BD9590",
  "windguruUID": "station123",
  "windguruPassword": "password",
  "enabled": true
}
```

**Delete station:**
```json
{
  "cmd": "delete_windguru_station",
  "index": 0
}
```

## Version History

- **v0.3** - Initial multi-station support
  - Up to 10 concurrent stations
  - Web UI management
  - Per-station rate limiting
  - Backward compatible with single-station mode
