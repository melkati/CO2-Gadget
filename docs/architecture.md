# Firmware Architecture

> Overview of the CO2-Gadget firmware structure, boot flow, and major subsystems.
> **Audience:** Developers contributing to or modifying the firmware.

---

## File Structure

```
CO2_Gadget.ino                        # Entry point: setup() + loop()
CO2_Gadget_Sensors.h                  # Sensor initialization, reading callbacks, PM variables
CO2_Gadget_Battery.h                  # Battery voltage reading and level calculation
CO2_Gadget_Outputs.h                  # Unified outputs (Buzzer + NeoPixel + GPIO relays)
CO2_Gadget_Buzzer.h                   # Piezo buzzer driver
CO2_Gadget_Neopixel.h                 # WS2812B addressable LED driver
CO2_Gadget_Preferences.h              # NVS preferences persistence (save/load/JSON import-export)
CO2_Gadget_Thresholds.h               # ThresholdManager for gated publishing (in libs/)
CO2_Gadget_DeepSleep.h                # Low power / deep sleep management
CO2_Gadget_Menu.h                     # On-screen menu system (ArduinoMenu library)
CO2_Gadget_Buttons.h                  # Push button handling (Button2 library)
CO2_Gadget_WIFI.h                     # WiFi + Web server + REST API + Captive Portal
CO2_Gadget_Improv.h                   # Improv WiFi serial configuration
CO2_Gadget_BLE.h                      # BLE (Sensirion MyAmbience App)
CO2_Gadget_BTHome.h                   # BTHome v2 BLE advertising, encoding and encryption
CO2_Gadget_MQTT.h                     # MQTT client + Home Assistant Discovery
CO2_Gadget_ESP-NOW.h                  # ESP-NOW communication
CO2_Gadget_Measurements.h             # Which measurements the display and the home page show
CO2_Gadget_TFT.h                      # TFT display driver (TFT_eSPI)
CO2_Gadget_ScreenUpload.h             # Web API to install screens in JSON files
CO2_Gadget_OLED.h                     # OLED display driver (U8g2)
CO2_Gadget_EINK.h                     # E-Ink display driver (GxEPD2)
CO2_Gadget_CircularBufferManager.h    # Rolling data buffer for the charts (web and display)
CO2_Gadget_History.h                  # Statistics and chart of that buffer, for the displays
GxEPD2Out.h                           # ArduinoMenu output driver for GxEPD2 e-ink displays
libs/CO2_Gadget_Thresholds/           # Threshold manager library (NVS persistence)
webserver/                            # Web UI source files (HTML, JS, CSS)
data/                                 # SPIFFS binary assets (minified + gzipped)
```

---

## Boot Flow

```
Power On / Reset
      │
      ▼
setup()
  ├── Serial.begin()
  ├── initPreferences()           # Load all NVS settings → RAM globals
  ├── initSensors()               # CanAirIO auto-detect + configure
  │     └── applyMeasurementIntervalToSensors()
  ├── initDisplay()               # TFT / OLED / E-Ink (board-specific)
  ├── initOutputs()               # GPIO, NeoPixel, Buzzer
  ├── initBLE()                   # (if SUPPORT_BLE)
  ├── initWIFI()                  # WiFi + Captive Portal + Web Server
  ├── initMQTT()                  # (if SUPPORT_MQTT)
  ├── initESPNow()                # (if SUPPORT_ESPNOW)
  ├── initMenu()                  # ArduinoMenu system
  └── fromDeepSleepTimer()?       # Check wake reason
        ├── Yes: skip full init, restore RTC flags
        └── No: cold boot, run full sequence
```

---

## Main Loop

```
loop()
  ├── updateLoopMetrics()         # Track max loop duration (loopMaxMs)
  ├── batteryLoop()               # Battery voltage and external power checks
  ├── utilityLoop()               # Periodic housekeeping tasks
  ├── improvLoop()                # Improv WiFi serial configuration
  ├── wifiClientLoop()            # WiFi maintenance, watchdog, captive portal
  ├── mqttClientLoop()            # Non-blocking MQTT connect + 1-entity/cycle HA Discovery
  ├── applyChangedSettingsToSensors() # Send a changed altitude, temperature offset or self-calibration
  ├── sensorsLoop()               # CanAirIO sensor polling
  ├── deepSleepLoop()             # (when deepSleepEnabled) Enter deep sleep when due
  ├── sensorDataLoop()            # Restart a silent SCD4x; discard the last reading if there are no new ones
  ├── outputsLoop()               # Buzzer + NeoPixel + relay state machine
  ├── processPendingCommands()    # Handle deferred calibration/settings commands
  ├── readingsLoop()              # Publish BLE/MQTT/ESP-NOW (gated by thresholds), update display
  ├── OTALoop()                   # ElegantOTA handler (when activeOTA is enabled)
  ├── adjustBrightnessLoop()      # Adaptive TFT brightness
  ├── buttonsLoop()               # Push button handling
  ├── menuLoop()                  # ArduinoMenu input processing
  └── BLELoop()                   # BLE / BTHome advertising and history sync
```

---

## Deep Sleep Cycle

```
HIGH_PERFORMANCE mode
  └── Continuous operation, no sleep

LOW_POWER mode
  └── loop() runs normally
        └── After `timeSleeping` seconds of inactivity:
              └── toDeepSleep()
                    ├── Save critical state to RTC memory
                    ├── Configure wake timer
                    └── esp_deep_sleep_start()

Wake (timer)
  └── setup() → fromDeepSleepTimer()
        ├── Restore WiFi/BLE/MQTT flags from RTC (or NVS fallback)
        ├── Cycle counters: bootCount++, wakeCount++
        ├── WiFi connect every N wake cycles
        ├── MQTT publish every N wake cycles
        ├── ESP-NOW send every N wake cycles (if SUPPORT_ESPNOW)
        ├── Display redraw every N wake cycles
        └── Resume loop()
```

### RTC Memory
Variables declared with `RTC_DATA_ATTR` are preserved across deep sleep:
- `measurementInterval` — Sensor sampling interval
- WiFi/BLE/MQTT wake flags (with NVS fallback in case of RTC corruption)
- Boot and wake cycle counters
- Requested calibration and history of the last readings, to check that they are stable (`CO2_Gadget_Calibration.h`)

**ESP32-S3 with native USB:** while a USB host (a PC) is connected, the device stays awake instead of entering deep sleep so the COM port does not vanish (and counts the USB host as external power). Chargers, power banks, and batteries still sleep normally. Build with `-DDEEP_SLEEP_EVEN_WITH_USB` to override this for testing.

---

## Network & Heap Resilience

- **Web server**: `ESPAsyncWebServer` caps concurrent requests at `WEB_MAX_REQUESTS_IN_FLIGHT` (default `3`), serializes static `.gz` asset delivery one file at a time with up to `WEB_ASSET_MAX_UNCONFIRMED` bytes sent and not confirmed, and responds with `503 Busy` (`Retry-After: 1`) when free heap is below `WEB_MIN_FREE_HEAP`, or below `WEB_MIN_FREE_HEAP_SHARED` while another response is being sent. The web pages run two requests at the same time at most (`fetchWithTimeout()` in `common.js`).
- **Access point selection**: when several access points share the SSID, a full channel scan joins the one with the best signal, on every connection and reconnection (3 to 7 s, depending on the board, instead of less than 1 s). A scan can miss the strongest one now and then. Wakes from deep sleep (battery) and devices with ESP-NOW active (channel shared by its peers) use the fast scan, which joins the first one found. There is no roaming while connected.
- **WiFi watchdog**: pings the gateway every 30 s; reconnects WiFi after 3 consecutive failures and restarts the device after 2 failed reconnect attempts.
- **Non-blocking MQTT**: DNS lookup and TCP connect run asynchronously without blocking `loop()`. Home Assistant Discovery publishes one entity per loop cycle to avoid overflowing the TCP send buffer, and system telemetry reports `maxAllocHeap` and `loopMaxMs`.

---

## ThresholdManager

The `ThresholdManager` library (`libs/CO2_Gadget_Thresholds/`) provides gated publishing to reduce bandwidth and power consumption.

### Architecture

```
ThresholdConfig (per output type)
  ├── co2: { absolute: 50, percentage: 0 }    # PPM or %
  ├── temp: { absolute: 2.0, percentage: 0 }  # °C or %
  └── hum: { absolute: 5.0, percentage: 0 }   # %RH or %

Output types:
  ├── DISPLAY_SHOW  → TFT/OLED/E-Ink redraw
  ├── MQTT_SEND     → MQTT publish
  ├── BLE_SEND      → BLE data update
  └── ESPNOW_SEND   → ESP-NOW transmit
```

Thresholds are persisted in NVS and configurable via web UI (`low_power.html`) or REST API (`/saveThresholds`).

With "Apply threshold only in low power mode" (`thrOnlyInLowP`, on by default), the thresholds of that output are ignored in high performance mode, as if they were disabled.

---

## Display System

Three independent display drivers, selected at compile time via feature flags:

| Driver | Library | Board Flavors |
|---|---|---|
| `CO2_Gadget_TFT.h` | TFT_eSPI | TTGO_TDISPLAY, TDISPLAY_S3, esp32dev_ST7789_240x320 |
| `CO2_Gadget_OLED.h` | U8g2 | esp32dev_OLED |
| `CO2_Gadget_EINK.h` | GxEPD2 | All ttgo-t5/ttgo-t7 e-ink variants |

On TFT displays, the values screen is a list of items (`ScreenItem`, in `CO2_Gadget_ScreenFile.h`: what to draw and where) that `drawScreen()` draws on the display or, with the `canvas` parameter, on a sprite of the size of the screen. To move something, change `mainScreenItems` in `CO2_Gadget_TFT.h`.

There are five built-in screens (`DisplayScreen`): main, climate, particles, summary and chart. The first three share the layout and only differ in their measurements (`getScreenMeasurements()`); the summary has its own (`summaryScreenItems`), and the chart is made with the items of the files (`makeChartScreen()`), so it needs `SUPPORT_SCREEN_FILES`. `screenList` has all the screens, also the installed ones, in the order of the user and with their seconds in the carousel. `getCurrentScreen()` returns the normal screen (`displayNormalScreen`, in RTC memory because timer wakes do not load the preferences) or the one requested with the buttons (`requestedScreen`), until `displayReturnTime`. A built-in screen whose sensor is missing is skipped; the particles one also in low power mode.

With `SUPPORT_SCREEN_FILES`, up to 8 more screens can be installed in JSON files ([format](screens.md)), `/screens/1.json` to `8.json`. They are the screens from `BUILT_IN_SCREENS` on. `findInstalledScreens()` checks them at the start and leaves in `installedScreens` the valid ones, and in `installedScreensWithCO2` those that can stay on the display while the CO₂ is high. `loadScreenFile()` reads it when the screen changes and `parseScreenFile()` validates it and turns it into the same list of items, without pointers inside. In low power mode, `keepScreens()` leaves them in RTC memory before the sleep (`KeptScreens`, 2 KB, with a checksum), only if something changed, and `restoreKeptScreens()` takes them from there: the wakes do not read the files. Without a valid copy, the built-in screens are used. `CO2_Gadget_ScreenUpload.h` has the web API of the list of screens, which also installs the files: it runs in the task of the web server, and tells the display with `screenFilesChanged`.

`CO2_Gadget_History.h` gives the charts and the statistics of the screens, without depending on the type of display: `HistoryChart` has the vertical scale and what to paint in each column, and `getHistoryStat()` the numbers. It reads the buffers of the web charts (one value per minute) from the main loop, the only one that writes them, and makes no copy. In low power mode those buffers are lost, so `SleepHistory` keeps the CO₂ averages of 15 minutes in RTC memory (about 200 bytes). Each timer wake adds its reading, and `keepHistory()` adds the buffer before the first sleep.

With the carousel on (`displayCarousel`), `getNormalScreen()` returns its current screen, and `updateCarousel()`, called from `displayShowValues()`, changes it when its time ends. Timer wakes draw the display only once, so there it changes on each draw (on e-ink displays, if its time is over). Its state is in RTC memory.

`CO2_Gadget_Measurements.h` decides which measurements are shown: a main value and up to three secondary ones (left, center and right), chosen by the user or automatic. It does not depend on the display type. The main screen of e-ink and OLED displays has its own fixed values.

The three types of display (`SUPPORT_SCREENS`) share the list of screens, the carousel, the reader of the files and `CO2_Gadget_ScreenStore.h`, which loads and keeps them. TFT displays draw in color, and only what changes (`drawScreen()`). `CO2_Gadget_ScreenMono.h` draws the whole image in black and white, with the few functions that `CO2_Gadget_EINK.h` or `CO2_Gadget_OLED.h` gives it, and inverts the high values. A chart is drawn again when its history has changed (`isMonoChartOld()`), although the measurements are the same; on e-ink, not before the usual time of a screen has passed. The main screen of these displays keeps its own code, to look as always. On e-ink, the carousel and the web page change the screen with a full refresh; new values, with a partial one.

Three notices take over the values screen on all the displays: no sensor data, calibration, and waiting for the first reading, in that order of priority. `getCalibrationNotice()` in `CO2_Gadget.ino` returns their text and each driver draws it in `showCalibrationNotice()`. E-ink displays get texts without a running time, not to refresh every second.

On a normal e-ink boot, the values screen waits at least seven seconds after the splash refresh finishes before drawing readings or notices. Sensor and network startup continue during this time. Deep-sleep wakes skip the hold.

`GxEPD2Out.h` provides an ArduinoMenu-compatible output driver for e-ink displays with partial refresh support.
