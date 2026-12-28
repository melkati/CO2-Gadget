# REST API Reference

> Complete reference of HTTP endpoints provided by the CO2-Gadget web server.
> **Audience:** Developers integrating with external systems (Home Assistant, Node-RED, Grafana, etc.).

**Base URL:** `http://<device-ip>/` or `http://<hostname>.local/`

---

## Sensor Readings (GET)

| Endpoint | Returns | Example |
|---|---|---|
| `/readCO2` | Current CO₂ in PPM | `892` |
| `/readTemperature` | Current temperature (°C) | `24.5` |
| `/readHumidity` | Current relative humidity (%) | `45.2` |
| `/readBatteryVoltage` | Battery voltage (V) | `4.10` |

**Note:** Temperature is always in Celsius regardless of display unit setting.

**No sensor data:** CO₂, temperature and humidity are `0` until the first reading, and also when the CO₂ sensor
gives no new readings for 3 measurement intervals (90 s at least; 3 sleep intervals in low power mode). The same
applies to `/status` and `/getLiveData`. Treat a CO₂ of `0` as "no data". Without a CO₂ sensor, `/getLiveData` leaves
out `co2`; the other endpoints keep sending `0`.

---

## System Information (GET)

| Endpoint | Returns |
|---|---|
| `/status` | JSON: `co2`, `temp`, `hum`, `battery`, `rssi`, `uptime`, `freeHeap`, `minFreeHeap`, `lastResetReason`, `wifiStatus`, `mqttStatus`, `bleStatus`, `bthomeStatus`, `espNowStatus` |
| `/getVersion` | JSON: `firmVerMajor`, `firmVerMinor`, `firmRevision`, `firmBranch`, `firmFlavour`, `firmBuildDate`, `firmBuildTime` |
| `/getFeaturesAsJson` | JSON: enabled features as boolean flags |
| `/getFreeHeap` | Free heap memory in bytes |
| `/getMinFreeHeap` | Minimum free heap since boot |
| `/getMaxAllocHeap` | Largest contiguous free heap block in bytes |
| `/getLiveData` | Single-request JSON polling payload used by `status.html` and the home page (`co2`, `temp`, `hum`, `batteryVoltage`, `maxAllocHeap`, `loopMaxMs`, heap and captive portal fields). With a particle sensor, also `pm25` and, if the sensor measures them, `pm1`, `pm4` and `pm10`, in µg/m³, or `null` without recent readings. Values without a sensor are left out. On TFT displays, `shown` lists the values chosen for the main screen, see below |
| `/getCaptivePortalStatusAsJson` | JSON with current captive portal state and remaining timeout |
| `/getWifiNetworksAsJson` | JSON list of visible 2.4 GHz WiFi networks |
| `/getMeasurementInterval` | Current measurement interval in seconds |
| `/pingServer` | Plain text: `Server is running` |

### Concurrency & Heap Protection
- Concurrent requests are capped at `WEB_MAX_REQUESTS_IN_FLIGHT` (default `3`), and static `.gz` assets are serialized one at a time, waiting until there is enough free heap.
- When free heap is below `WEB_MIN_FREE_HEAP` (default `16000` bytes), or below `WEB_MIN_FREE_HEAP_SHARED` (default `26000`) while another response is being sent, the server responds with `503 Busy` and `Retry-After: 1` (retried automatically by the web UI).

### `/status` example response:
```json
{
  "co2": 892,
  "temp": 24.5,
  "hum": 45.2,
  "battery": 4100,
  "rssi": -65,
  "uptime": 123456,
  "freeHeap": 84200,
  "minFreeHeap": 62100,
  "lastResetReason": "DEEP_SLEEP_WAKE",
  "wifiStatus": "connected",
  "mqttStatus": "connected",
  "bleStatus": "active",
  "bthomeStatus": "active",
  "espNowStatus": "disabled"
}
```

---

## Configuration

### Get All Preferences (GET)
```
GET /getActualSettingsAsJson
```
Returns JSON object with all current settings (sensor type, thresholds, WiFi config, display settings, etc.).

`tempOffset` is the temperature offset (°C, subtracted from the readings). `tempOffsetLP` is the one used in low power mode; an empty string means that it is not set and `tempOffset` is used in both modes.

### Change a Setting (GET)
```
GET /settings?Parameter=Value
```
Changes a setting and applies it immediately. Only the parameters of this table exist, and their names are case sensitive. Send one per request, except `showTemp`, `showHumidity` and `showBattery`, which can go together. A request without any parameter of this table answers `400`.

| Parameter | Value | Description | Saved |
|---|---|---|---|
| `MeasurementInterval` | Depends on the sensor, see below | Measurement interval (seconds) | Yes |
| `CalibrateCO2` | 400–2000 | Request a calibration to this value (ppm). The range depends on the sensor, see [Calibration](#calibration) | When the calibration is applied |
| `ToggleDisplayReverse` | None | Rotate the display 180° from its current position | No |
| `setDisplayBrightness` | 1–255 (T-Display-S3: 1–16) | Display brightness, on TFT and OLED displays. Other values answer `400` and change nothing | No |
| `showTemp`, `showHumidity`, `showBattery` | `true`/`false` or `1`/`0` | Show each value on the display. Those not sent do not change | No |
| `displayShowBatteryVoltage` | `true`/`false` | Show the battery voltage on the display | No |
| `SetVRef` | Number | ADC reference voltage (mV) | No |

Those not saved are for trying a value: they last until the device restarts. They are also stored if the settings are saved before that, from the web page, `/savePreferences` or the menu of the device. To keep any other setting, use [`/savePreferences`](#save-multiple-preferences-post).

`MeasurementInterval` accepts these values, in whole seconds, for the sensor detected:

| Sensor | Seconds |
|---|---|
| SCD30 | 2–1800 |
| SCD40, SCD41 | 5–3600 |
| CM1106, CM1106SL-NS | 2–600 |
| MH-Z19, Senseair S8, or no CO₂ sensor | 2–3600 |

It answers `200` if the interval is applied and saved, `400` without changing anything if the value is not valid, and `500` if it is applied but cannot be saved. `/getActualSettingsAsJson` gives the limits of the device in `measurementIntervalMin` and `measurementIntervalMax`.

### Get BTHome Bind Key (POST)
```
POST /getBTHomeBindKey
```
Returns the BTHome AES-CCM bind key (32 hex characters). Requires a confirmation prompt on the client; response includes `Cache-Control: no-store` headers.
```json
{"bthomeBindKey": "a1b2c3d4e5f67890..."}
```
**Security note:** The bind key is deliberately excluded from `/getActualSettingsAsJson` and is only accessible via this dedicated endpoint.

### Save Multiple Preferences (POST)
```
POST /savePreferences
Content-Type: application/json

{"measurementInterval": 30, "co2OrangeRange": 800, "co2RedRange": 1200}
```
The names are those of `/getActualSettingsAsJson`, not those of `/settings`, and they are case sensitive: unknown ones are ignored. Send only the settings to change. A `measurementInterval` out of the range of the sensor is set to the nearest limit.

Returns `200 OK` on success, `400` if the body is not valid JSON and `500` if the preferences are not saved: the storage cannot be opened, or `bthomeBindKey` is not a valid key.

On TFT displays, `dispMain`, `dispLeft`, `dispCenter` and `dispRight` choose the values on the screen: `0` automatic, `1` CO₂, `2` temperature, `3` humidity, `4` PM2.5, `5` none (not for `dispMain`).

The home page follows them. `/getLiveData` gives the result in `shown`, with the automatic values already decided and without those that have no sensor: the main value first, then the left, center and right ones, for example `["temp", "co2", "hum"]`. The names are those of the values in the same response (`co2`, `temp`, `hum`, `pm25`). `shown` is left out when the four settings are automatic and `showTemp` and `showHumidity` are on, and on boards without a TFT display: the home page then uses its default layout.

On TFT and e-ink displays, `dispScreen` is the screen that stays on the display: `main`, `climate`, `particles`, `summary`, `chart` (only with `SUPPORT_SCREEN_FILES`), or `1` to `8` for an installed one. `dispReturn` is the time in seconds to go back to it after using the buttons (0 to 3600, `0` = never).

`scrList` has all the screens in their order, each one with its seconds in the carousel (0 to 3600, `0` = only with the buttons) or `off` to hide it, for example `main:10,1:20,climate:0,particles:off,summary:10,chart:10`. The screens that are left out go at the end, with 10 seconds. On e-ink displays they have 300 seconds, and a time from 1 to 179 is stored as 180. The setting also has the places of the installed screens that are free.

`dispCarousel` (`0` or `1`) turns on the carousel. With `carouselCO2` (`0` or `1`), the display stays on a screen with the CO₂ while it is above the red threshold (`co2RedRange`).

BTHome sensor selection is accepted as a partial JSON object `{"bthomeSensors": {"co2": true, "pm25": false}}` — only changed keys are applied.

### Save Thresholds (POST)
```
POST /saveThresholds
Content-Type: application/json

{
  "display": {"co2": 50, "temp": 2.0, "hum": 5.0},
  "mqtt": {"co2": 100, "temp": 3.0, "hum": 10.0},
  "ble": {"co2": 50, "temp": 2.0, "hum": 5.0},
  "espnow": {"co2": 100, "temp": 3.0, "hum": 10.0}
}
```

### Get Thresholds (GET)
```
GET /getThresholdsAsJson
```
Returns JSON with current threshold configuration for all output types.

---

## Calibration

| Endpoint | Description |
|---|---|
| `GET /getCalibrationStatus` | Returns the calibration state as JSON (see below) |
| `GET /settings?CalibrateCO2=400` | Start FRC at 400 PPM. The valid range depends on the sensor (see below); other values return error 400. |

### Calibration status fields
- `pendingCalibration`: requested, not started yet
- `calibrationInProgress`: waiting for stable readings; the value is not applied yet
- `calibrationTargetPpm`: reference value that the sensor uses (the rejected one if the reason is `"invalidValue"`)
- `calibrationMinPpm`, `calibrationMaxPpm`: values accepted for this sensor
- `calibrationFixedPpm`: the sensor always calibrates to this value, whatever is requested. `0` if it uses the requested one
- `calibrationDurationSeconds`: time of stable readings needed, starting from none
- `calibrationRemainingSeconds`: minimum remaining time. It takes longer if the air is not stable
- `calibrationMaxWaitSeconds`: the calibration is cancelled if the readings are not stable this long after the request
- `calibrationAir`: `"stable"`, `"unstable"` or `"measuring"` (not enough readings yet). Also valid with no calibration requested
- `calibrationSpreadPpm`, `calibrationDriftPpm`: difference between the highest and the lowest reading, and between the averages of the older and the newer half
- `calibrationResult`: `"ok"`, `"unverified"` (sent, but the sensor does not confirm it), `"failed"` or empty, for the last calibration since power on
- `calibrationFailReason`: `"unstable"`, `"noReadings"`, `"rejected"` (by the sensor, or it did not reply), `"invalidValue"` or empty
- `warmupReadings`, `warmupReadingsRequired`, `warmupSecondsRequired`: readings used to check the stability

### Reference value and result for each sensor

| Sensor | Accepted (ppm) | Calibrates to | Result |
|---|---|---|---|
| SCD30, SCD40, SCD41 | 400–2000 | The requested value | `ok` or `failed` |
| CM1106, CM1106SL-NS | 400–1500 | The requested value | `ok` or `failed` |
| Senseair S8 | 400–450 | Always 400 | `ok`, `failed`, or `unverified` if it accepts the command but does not report the end in about 10 s |
| MH-Z19 | 400–450 | Always 400 | `unverified`, because it does not reply to the command, or `failed` if it stops responding |

The command of the MH-Z19 and the S8 has no value: it always means 400 ppm. Values above 450 are rejected, because
calibrating to 400 in air with more CO2 would spoil the readings. The same limits apply to the menu, MQTT, BLE and ESP-NOW.

### When the calibration is applied
The sensor is calibrated only if its last readings are stable. The readings before the request count, so it is
applied right away if the device was already in stable air. If not, it waits. A new request replaces the one that is
waiting; if its value is not valid, it is ignored.

| Sensor | Stable readings needed | Cancelled after |
|---|---|---|
| SCD40, SCD41 | 3 min and 5 readings | 15 min |
| SCD30 | 2 min and 4 readings | 15 min |
| SCD30 in low power mode | 6 min or 5 sleep intervals, and 4 readings | 3 times that |
| MH-Z19 | 20 min | 40 min |
| CM1106, CM1106SL-NS | 2 min or 3 measurement periods, and 3 readings | 15 min or 3 times that |
| Senseair S8 | 2 min and 3 readings | 15 min |

With long measurement or sleep intervals the limit is longer. Stable means a spread of 30 ppm at most (or 5 %)
and a drift of 10 ppm at most (or 2 %), whichever is greater. The readings are kept across deep sleep cycles.
They are discarded when the sensor starts or is calibrated, when readings are missing, and when the altitude,
the temperature offset, the automatic self-calibration, the pressure (more than 5 mbar) or the measurement
interval changes.

### Calibration over MQTT

| Topic | Direction | Payload |
|---|---|---|
| `<root topic>/calibration` | To the device | Reference value in ppm, for example `415` |
| `<root topic>/calibration/complete` | From the device | JSON with the outcome |

The outcome is published once when a calibration ends, applied or not, whatever it was requested from:

```json
{"result":"ok","targetPpm":415,"failReason":""}
```

`result`, `targetPpm` and `failReason` have the same values as `calibrationResult`, `calibrationTargetPpm` and
`calibrationFailReason` above. The message is not retained. Without a connection to the broker, it is sent when it
is back, unless another calibration starts first. In low power mode it is sent on the next wake that connects to
the broker, so "Send Data via MQTT on Wakeup" and "Connect to WiFi Every (Cycles)" must be set.

---

## Circular Buffer / Charts

| Endpoint | Description |
|---|---|
| `GET /circularBufferData` | History, one value per interval. Without parameters: CO₂. Optional: `measurement=pm25`, and `start` and `end` (indexes) for only a part of it |

Answer of `/circularBufferData`:

```json
{"start":0,"end":2,"lastTimestamp":60000,"intervalDuration":60000,"age":12500,"measurements":["co2","pm25"],"data":[812,0,820]}
```

- `data`: averages of each interval (`intervalDuration`, in ms). The last one is the most recent.
- `age`: ms since the end of the interval of the most recent value. Each value before it is exactly one `intervalDuration` older.
- `lastTimestamp`: end of the interval of the first value, in ms since the device started.
- `measurements`: what has history. There is no `pm25` until a particle sensor gives a reading, and no `co2` on a device with only a particle sensor.
- When the readings are further apart than the interval, the last value is repeated until the next reading.
- An interval without sensor data is `0` in CO₂ and `null` in PM2.5, where 0 is a valid value.
- PM2.5 has the same intervals as CO₂. The history is in RAM: 24 hours by default, lost on a restart and in low power mode.

---

## Screenshot (boards built with `SUPPORT_SCREENSHOT`)

| Endpoint | Description |
|---|---|
| `GET /screenshot` | Returns an interactive HTML page that triggers async capture and previews/downloads `/screenshot.bmp` |
| `POST / GET /api/screenshot/start` | Initiate screenshot capture |
| `GET /api/screenshot/status` | Returns JSON with progress (0–100%), `ready`, `error` and a `message` (for example `not enough space` or `incomplete file`) |
| `POST / GET /api/screenshot/reset` | Cancel screenshot capture, or delete the last captured image from the device |
| `GET /screenshot.bmp` | Returns the captured BMP image from SPIFFS, or 404 if there is no finished capture |

**Note:** only the TTGO T-Display builds have it today. On the other boards these URLs do not exist and answer like any unknown one (400 "Not found"). See [Display screenshots](build-configuration.md#display-screenshots).

---

## Screens of the Display (TFT and e-ink boards)

The built-in screens are `main`, `climate`, `particles`, `summary` and, on boards built with `SUPPORT_SCREEN_FILES`, `chart`. On those boards built with `SUPPORT_SCREEN_FILES`, up to 8 more can be installed, in the places `1` to `8`. The format of the files is in [Screens in JSON files](screens.md).

| Endpoint | Description |
|---|---|
| `GET /api/screens` | JSON with the settings and the list of screens |
| `GET /api/screens/file?screen=1` | An installed file, or 404 |
| `POST /api/screens/upload?screen=new` | Checks the file, which is the body of the request, and installs it in the first free place. With a number, in that place, instead of the file that it has |
| `POST /api/screens/delete?screen=1` | Deletes an installed file. If it was the normal screen, the main one takes its place |

Without `SUPPORT_SCREEN_FILES` there is only the first one. The order and the settings are changed with [`/savePreferences`](#save-multiple-preferences-post).

`/api/screens` gives `display` (`tft` or `eink`), `size` (width and height), `minSeconds` (the shortest time of a screen in the carousel, besides 0), `lowPower` (`true`: the device sleeps, and the installed screens must fit in 2 KB), `maxInstalled` (`0` without `SUPPORT_SCREEN_FILES`), `format` (the newest version of the format that the firmware reads), `maxSize` (bytes of a file), `available` (free bytes for files), `normal` (the normal screen), `returnTime` (seconds), `carousel`, `stayOnCO2` and `screens`, in their order. Each screen has:

| Property | Meaning |
|---|---|
| `screen` | `main`, `climate`, `particles`, `summary`, `chart` or the number of its place |
| `builtIn` | `false` for an installed one |
| `name` | The one of the file, or the one of the built-in screen |
| `shown` | `false` if the user hides it |
| `seconds` | In the carousel (`0` = only with the buttons) |
| `available` | `false` if the device cannot show it now: a built-in one without its sensor, or an installed one that is not valid or, after waking up in low power mode, did not fit |
| `bytes`, `id`, `author`, `license` | Only for an installed one, from its file |

```bash
curl -H "Content-Type: application/json" --data-binary @my-screen.json "http://<device-ip>/api/screens/upload?screen=new"
```

The answer is `{"ok":true}`, with the place in `screen` after an upload, or for example `{"ok":false,"error":"color","item":3}`: the property with the wrong value and the number of its item, if it is in one. The other errors are:

| Code | `error` | Meaning |
|---|---|---|
| 400 | `JSON` | The file is not valid JSON |
| 400 | `file size` | There is no body, or it was sent as a form |
| 400 | `screen` | Not one of the places of the installed screens |
| 403 | `origin` | The request comes from a page of another site |
| 409 | `full` | All the places are used |
| 413 | `file size` | More than `maxSize` bytes. Nothing is stored |
| 503 | `memory`, `busy` | Not enough free memory, or another upload is in progress. Try again |
| 507 | `space`, `write` | Not enough free space, or what was stored is not what was sent |

A file is stored with another name, read back and checked before it replaces the old one, so an error or a power cut leaves the old file or the new one, never part of one.

**Other sites:** the web interface has no password. Uploads and deletions are rejected when the `Origin` header, which browsers add, is not the address of the device. Requests without it, such as those of `curl`, are accepted. Behind a proxy, keep the original `Host` header.

---

## Operational Commands (GET)

| Endpoint | Description |
|---|---|
| `/restart` | Reboot the ESP32 |
| `/goLowPower` | Enter deep sleep as soon as the reply is sent |

---

## Web Pages

These are HTML pages served from SPIFFS (gzipped, with iOS fallback):

| URL | Description |
|---|---|
| `/` or `/index.html` | Real-time CO₂/temperature/humidity dashboard |
| `/preferences.html` | Full device settings (gear icon in navbar) |
| `/status.html` | System status with colored feature badges, `freeHeap`, Largest Free Block, and Max Loop Time |
| `/calibration.html` | Live CO₂ readings and FRC calibration form |
| `/charts.html` | Historical data with interactive Highcharts graphs and CSV/JSON/PNG/SVG export |
| `/low_power.html` | Deep sleep threshold configuration (4-tab interface) |
| `/screens.html` | Install, download and delete [screens in JSON files](screens.md) (linked from Preferences). Accepts [links of the gallery](screens.md#from-the-gallery): `#install=<id>`. Only on TFT and e-ink boards built with `SUPPORT_SCREEN_FILES` |
| `/ota.html` | OTA firmware upload (linked from Preferences → Maintenance). `/update` and `/ota/*` answer `403` while OTA is off (device menu: WIFI Config → OTA Enable) |

All pages support dark/light mode (auto-detected + manual toggle, persisted in `localStorage`).

---

## Web Assets (Static Files)

| URL | Content-Type | Description |
|---|---|---|
| `/index.js` | `application/javascript` | Home page dashboard (bundles common + themes + index) |
| `/preferences.js` | `application/javascript` | Device settings page |
| `/status.js` | `application/javascript` | System status page |
| `/calibration.js` | `application/javascript` | CO₂ calibration page |
| `/charts.js` | `application/javascript` | Historical charts with Highcharts |
| `/low_power.js` | `application/javascript` | Deep sleep threshold config |
| `/ota.js` | `application/javascript` | OTA firmware upload, and the shared code of `/screens.html` |
| `/screens.js` | `application/javascript` | Screens page. It has no copy of the shared code, to save space |
| `/style.css` | `text/css` | Apple-inspired design system |
| `/favicon.ico` | `image/png` | Browser tab icon |

All `.gz` files are served only when the client sends `Accept-Encoding: gzip`.
Otherwise `serveGzippedFile()` returns a minimal HTML fallback page.
Bundle naming was consolidated from `index.v2.js` to `index.js` (PR #296).
