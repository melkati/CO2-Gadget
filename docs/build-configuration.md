# Build Configuration Reference

> Complete guide to CO2-Gadget build options, feature flags, and platformio.ini configuration.
> **Audience:** Developers compiling from source.

---

## Feature Flags

Define these in `platformio.ini` under `[features]` → `build_flags`. Comment out any line to disable the feature.

| Flag | Default | Purpose |
|---|---|---|
| `SUPPORT_BLE` | ON | BLE / Sensirion MyAmbience App via NimBLE-Arduino |
| `SUPPORT_BTHOME_BLE` | ON | BTHome v2 BLE advertisements for Home Assistant. Requires `SUPPORT_BLE`. |
| `SUPPORT_LOW_POWER_PRESSURE` | **OFF** | Read BME280 pressure on deep-sleep wake (forced I²C per wake). Needs `SUPPORT_BTHOME_BLE` + `SUPPORT_LOW_POWER`. |
| `SUPPORT_BUZZER` | ON | Passive piezo buzzer for CO₂ alerts |
| `SUPPORT_ESPNOW` | **OFF** | ESP-NOW long-range radio protocol |
| `SUPPORT_MDNS` | ON (off on `esp32dev_ST7789_240x320`, to save flash) | mDNS hostname resolution (`CO2-Gadget.local`) |
| `SUPPORT_MQTT` | ON | MQTT client for publishing + commands |
| `SUPPORT_MQTT_DISCOVERY` | ON | Home Assistant auto-discovery via MQTT |
| `SUPPORT_OTA` | ON | Over-the-air firmware updates via ElegantOTA |
| `SUPPORT_LOW_POWER` | ON | Deep sleep / low power mode support |
| `DEEP_SLEEP_EVEN_WITH_USB` | **OFF** | ESP32-S3 with native USB only. By default the device does not deep sleep while a PC is connected (deep sleep makes the COM port vanish). Enable it to test low power with the PC connected. |
| `BTN_WAKEUP_EXT1` | T5 boards | The button on `BTN_WAKEUP` wakes the device up from deep sleep. Classic ESP32 only. The pin must be an RTC GPIO with an external pull-up: without it, the pin floats and can wake the device up at random. |
| `SUPPORT_PARTICLES_UART` | ON | Automatic detection of particle sensors on a serial port (Plantower, SDS011, IKEA Vindriktning). See [UART particle sensors](#uart-particle-sensors) |
| `PARTICLES_RX_GPIO` | not set | RX pin for the UART particle sensor, if it is not the one of the UART sensors |
| `SUPPORT_CIRCULAR_BUFFER` | ON | In-memory rolling data buffer for web charts |
| `SUPPORT_SCREEN_FILES` | ON | [Screens in JSON files](screens.md) of the filesystem, the web page to install them and the 24-hour chart screen. Only used with TFT and e-ink displays |
| `SUPPORT_TFT` | Board-specific | TFT color display (ST7789, ST7735) |
| `SUPPORT_SCREENSHOT` | Board-specific | Web screenshot of the display, read back from its memory. Needs `SUPPORT_TFT`. Without it there is no `/screenshot` page nor endpoints |
| `SUPPORT_OLED` | Board-specific | OLED display (SSH1106, SSD1306) |
| `SUPPORT_EINK` | Board-specific | E-Ink display (GxEPD2) |
| `EINK_FULL_REFRESH_EVERY` | 30 | Partial refreshes of the e-ink screen in normal mode before a full one |
| `CO2_GADGET_ICON_SET` | `1` (`2` on e-ink) | Display `16×16` icon set (`1`=Minimal Line, `2`=Solid Bold, `3`=Color-Coded, `4`=Tech Instrument). Only the selected set is compiled, so memory usage stays the same. |
| `SUPPORT_CAPTIVE_PORTAL` | **Always ON** | Captive portal for first-boot WiFi config (defined in `CO2_Gadget.ino`) |

### UART particle sensors

With `SUPPORT_PARTICLES_UART`, the firmware listens on the RX pin of the board's UART ([pinout](hardware-pinout.md)) and recognizes the sensor by its data. By default it does so only while the selected CO₂ sensor is the automatic one (I²C), because a UART CO₂ sensor uses the same pin.

Set another pin to use both at the same time, in the `build_flags` of your environment:

```ini
    -DPARTICLES_RX_GPIO=25   ; Any free pin of your board
```

It is also needed on `ttgo-t7-EINKBOARDGDEM029T94`, where the RX pin (GPIO 15) is the touch pin that wakes up the board. A particle sensor on I²C has priority over a UART one. In low power mode, particles are not measured and the firmware cannot stop the fan of a UART sensor.

---

## Debug Flags

Uncomment in `platformio.ini` under `[debug]` → `build_flags`:

| Flag | Purpose |
|---|---|
| `DEBUG_EINK` | E-Ink display debug output |
| `DEBUG_NEOPIXEL` | NeoPixel LED debug |
| `DEBUG_PREFERENCES` | Print preferences on load/save |
| `DEBUG_WIFI_EVENTS` | WiFi connection events |
| `DEBUG_BLE` | BLE service/advertising debug |
| `DEBUG_THRESHOLDS` | Threshold evaluation debug |
| `DEBUG_IMPROV_WIFI` | Improv Serial WiFi config debug |
| `DEBUG_CAPTIVE_PORTAL` | Captive portal DNS/HTTP debug |
| `WIFI_PRIVACY` | Hide passwords in serial output |
| `CORE_DEBUG_LEVEL` | ESP-IDF log level: 0=None, 1=Error, 2=Warning, 3=Info, 4=Debug, 5=Verbose |

---

## Board Flavors (Build Environments)

All available environments are listed under `[platformio]` → `default_envs` in `platformio.ini`.

| Flavor | Chip | Display | BLE Support |
|---|---|---|---|
| `esp32dev` | ESP32 | None | ✅ |
| `esp32dev_OLED` | ESP32 | OLED 128×64 (SSH1106) | ✅ |
| `esp32dev_ST7789_240x320` | ESP32 | TFT 240×320 (ST7789) | ✅ |
| `TTGO_TDISPLAY` | ESP32 | TFT 240×135 (ST7789) | ✅ ⚠️ Flash tight (90.5%) |
| `TTGO_TDISPLAY_SANDWICH` | ESP32 | TFT 240×135 (ST7789) | ✅ |
| `TDISPLAY_S3` | ESP32-S3 | TFT 320×170 (ST7789) | ✅ |
| `ttgo-t5-EINKBOARDGDEM0213B74` | ESP32 | E-Ink 2.13″ (GDEM0213B74) | ✅ |
| `ttgo-t5-EINKBOARDDEPG0213BN` | ESP32 | E-Ink 2.13″ (DEPG0213BN) | ✅ |
| `ttgo-t5-EINKBOARDGDEW0213M21` | ESP32 | E-Ink 2.13″ (GDEW0213M21) | ✅ |
| `ttgo-t7-EINKBOARDGDEM029T94` | ESP32 | E-Ink 2.9″ (GDEM029T94) | ✅ |
| `ttgo-t7-WEACT_GDEH0154D67` | ESP32 | E-Ink 1.54″ (GDEH0154D67) | ✅ |
| `ttgo-t7-WEACT_DEPG0213BN` | ESP32 | E-Ink 2.13″ (DEPG0213BN) | ✅ |
| `ttgo-t7-WEACT_GxEPD2_290_BS` | ESP32 | E-Ink 2.9″ (GDEM029C90) | ✅ |

**Build example:**
```bash
pio run -e TTGO_TDISPLAY --target upload
```

---

## C++ Exceptions

All the environments are built without C++ exceptions, which frees 138 to 148 KB of flash, depending on the board. Two options in `platformio.ini` do it: `-fexceptions` in `build_unflags` (section `[env]`) removes the default of the Arduino framework, and `-fno-exceptions` in `build_flags` (section `[compiler]`) turns them off.

- `try`, `catch` and `throw` do not compile, in the firmware or in a library. Check the returned value of each function instead: for example, `preferences.begin()` returns `false` if it fails.
- An environment that sets its own `build_unflags` must include `${env.build_unflags}`, so that the defaults of the framework do not come back.
- Running out of memory in `new` restarts the device, as it did before.

To use a library that needs exceptions, delete the line with `-fno-exceptions`: the compiler enables them by default.

---

## Library Dependencies

| Library | Version | Source |
|---|---|---|
| AsyncTCP | `^3.4.10` | ESP32Async |
| ESPAsyncWebServer | `^3.11.0` | ESP32Async |
| ArduinoJson | `7.4.3` | bblanchon |
| ArduinoMenu | `4.21.4` (exact) | neu-rah |
| TFT_eSPI | `^2.5.43` | bodmer |
| GxEPD2 | `^1.5.6` | zinggjm |
| U8g2 | `^2.32.6` | olikraus |
| Adafruit NeoPixel | `^1.10.3` | adafruit |
| NimBLE-Arduino | `^2.3.4` | h2zero |
| arduino-ble-gadget | `#historyInterval-v2` | melkati (fork) |
| canairio_sensorlib | latest | kike-canaries |

---

## Known Limitations

### TTGO_TDISPLAY Flash Usage
With BLE enabled: **90.5%** flash used (1.60 MB / 1.77 MB app partition), about 160 KB headroom. Any significant feature addition may overflow. Consider:
- Disabling BLE on TTGO_TDISPLAY builds if not needed
- Using a custom partition table with a larger app partition

### Display screenshots
A screenshot is read back from the memory of the display, and not every display returns it well. `SUPPORT_SCREENSHOT` is therefore set per board, only after checking a real capture against the display:

| Board | Screenshot | Reason |
|---|---|---|
| `TTGO_TDISPLAY`, `TTGO_TDISPLAY_SANDWICH` | On | Clean captures, checked on the Sandwich |
| `TDISPLAY_S3` | Off | `TFT_eSPI::readPixel()` is not reliable on its 8-bit parallel bus: garbage, repeated parts and wrong colours |
| `esp32dev_ST7789_240x320` | Off | Not tested on a board yet |
| OLED and e-ink | Off | Not supported |

When adding a board, enable the flag, take several captures and leave it on only if they match the display.
