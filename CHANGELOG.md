# Changelog

All notable changes to CO2-Gadget are documented in this file.

Format follows [Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

---

## [Unreleased]

### Added
- **Several screens on OLED displays** (#335): climate, particles, summary and the 24-hour chart, besides the main one, which does not change. A short press of the buttons goes to the previous or next one, and the menu and Preferences → Open Screens have the normal screen and the carousel, off by default. A high CO₂ or PM2.5 is drawn inverted, except on the main screen. [Screens in JSON files](docs/screens.md#oled-displays) also work, with `"display": "oled"`. Without a CO₂ sensor, the display shows the particles screen. (`CO2_Gadget_OLED.h`, `CO2_Gadget_ScreenMono.h`)
- **Several screens on e-ink displays** (#335): climate, particles, summary and the 24-hour chart, besides the main one, which does not change. Choose the normal one or turn on the carousel in the menu or in Preferences → Open Screens. The carousel is off by default, with 5 minutes for each screen and at least 3, to look after the display. A high CO₂ or PM2.5 is drawn inverted, except on the main screen. [Screens in JSON files](docs/screens.md#e-ink-displays) also work, with `"display": "eink"`. Without a CO₂ sensor, the display shows the particles screen. (`CO2_Gadget_EINK.h`, `CO2_Gadget_ScreenMono.h`, `CO2_Gadget_ScreenStore.h`)
- **24-hour chart on TFT displays** (#335): a new built-in screen shows the CO₂ of the last 24 hours, or the PM2.5 if there is only a particle sensor, with the colours of the thresholds and the lowest and highest values. It is in the carousel and with the buttons, like the others. The [screens in JSON files](docs/screens.md#charts-and-statistics) can also have charts of the CO₂ and the PM2.5, of 1 to 24 hours, and the minimum, maximum and average of that time. In low power mode the chart has one CO₂ value every 15 minutes. (`CO2_Gadget_History.h`, `CO2_Gadget_TFT.h`, `CO2_Gadget_ScreenFile.h`)
- **Web: page of the screens** (#335): on TFT displays, Preferences → Open Screens has the list of all the screens: their order, which ones are shown, the seconds of each one in the carousel and the normal one. It also installs [screens in JSON files](docs/screens.md), with a button or by dropping them, and downloads or deletes them. The device checks each file before storing it, and says what is wrong. The backup of the preferences includes the screens and their settings, and the update page warns that updating the filesystem erases them. Uploads from pages of other sites are rejected. New endpoints in `/api/screens`. (`CO2_Gadget_ScreenUpload.h`, `webserver/screens.html`, `webserver/screens.js`, `webserver/preferences.js`)
- **Web: screens from the gallery** (#335): the screens page has a link to the [screen gallery](https://co2gadget-screens.emariete.com/). Its Install button opens the page of the device with the screen already chosen, for the size of its display, and the device stores nothing until you press Install. The browser gets the file, so the device does not need Internet. `/api/screens` gives the version of the format that the firmware reads in `format`. (`webserver/screens.html`, `webserver/screens.js`, `CO2_Gadget_ScreenUpload.h`)
- **Screen editor** (#335): an [external page](https://co2gadget-screens.emariete.com/editor.html) to make screens for TFT, e-ink and OLED displays, or change the ones of the gallery, without writing the JSON. It shows the screen as the device draws it and makes the same checks, and saves the file to install it in the screens page. It takes no flash. ([docs/screens.md](docs/screens.md#with-the-editor))
- **Screens in JSON files on TFT displays** (#335): up to 8 screens can be added to the built-in ones, each one in a file, with values (including PM1, PM4 and PM10), units, texts, lines, rectangles and icons, and colours that follow the thresholds. A file that is not valid is skipped, and the serial port says what is wrong. In low power mode, the device keeps up to 2 KB of them in RTC memory, so it does not read the files on each wake. The menu of the device shows the name of each one. The built-in screens are also included as files for the three display sizes, to start from them, and the guide has a text to ask an AI assistant for a screen. Format, JSON schema and examples in [docs/screens.md](docs/screens.md); new build flag `SUPPORT_SCREEN_FILES`. (`CO2_Gadget_ScreenFile.h`, `CO2_Gadget_TFT.h`)
- **Carousel of screens on TFT displays** (#335): the display can change between its screens by itself. It is off by default; turn it on in the menu of the device or in Preferences → Open Screens, where each screen has its time in seconds (10 by default, 0 leaves it out). While the CO₂ is above the red threshold, the display stays on a screen with the CO₂ (it can be turned off). The menu, a screen chosen with the buttons and a display that is off pause it. In low power mode it changes on each wake that draws the display. (`CO2_Gadget_Measurements.h`)
- **Several screens on TFT displays** (#335): besides the main one, there are a climate screen (big temperature), a particles screen (big PM2.5) and a summary with all the measurements. Outside the menu, a short press of the buttons goes to the previous or next screen, and the display returns to the normal one after 30 seconds; a long press opens the menu, as before. With the display off, a press only turns it on, now with either button. In Preferences → Open Screens you can choose the normal screen (also in the menu of the device), hide the others, change their order and the time to return. Without pressing the buttons, the display is the same as before. (`CO2_Gadget_TFT.h`, `CO2_Gadget_Measurements.h`, `CO2_Gadget_Buttons.h`)
- **Web: PM2.5 history in the charts** (#170, #375): with a particle sensor, the charts page shows the last 24 hours of PM2.5 below the CO₂, with the same time axis, and exports both. The history takes 3 KB of RAM, only with a particle sensor. `/circularBufferData` gives it with `measurement=pm25`. (`CO2_Gadget_CircularBufferManager.h`, `CO2_Gadget_WIFI.h`, `webserver/charts.js`)
- **Particle sensors on a serial port** (#170): Plantower PMS x003, Nova SDS011 and IKEA Vindriktning are detected automatically on the RX pin of the UART, with nothing to select and only one data wire. They work together with an I²C CO₂ sensor or alone; with a UART CO₂ sensor, build with `PARTICLES_RX_GPIO` set to another pin. New build flag `SUPPORT_PARTICLES_UART`, on by default. Tested on a T-Display-S3 with simulated data, not with real sensors yet. (`CO2_Gadget_ParticleFrames.h`, `CO2_Gadget_Sensors.h`, `platformio.ini`)
- **Choose what the TFT display shows**: the big value can be CO₂, temperature, humidity or PM2.5, and there are three places for secondary values (left, center and right). Set them in Preferences → Display; the main value is also in the menu of the device. The automatic setting keeps the screen as it was, and adds PM2.5 when there is a particle sensor. ([#335](https://github.com/melkati/CO2-Gadget/issues/335), `CO2_Gadget_Measurements.h`, `CO2_Gadget_TFT.h`)
- **MQTT: result of the calibration** (#289): when a calibration ends, applied or not, the device publishes it once in `<root topic>/calibration/complete`, as JSON with the result, the reference value and, if it failed, the reason. In low power mode it is sent on the next wake that connects to the broker. (`CO2_Gadget_MQTT.h`, `CO2_Gadget.ino`, `CO2_Gadget_DeepSleep.h`)

- **Particle sensors work without a CO2 sensor** (#170): the device no longer publishes CO₂ as 0 ppm, nor the green alarm, and TFT displays show PM2.5 as the main value. Temperature and humidity are published only if there is a sensor for them. (`CO2_Gadget_Sensors.h`, `CO2_Gadget_MQTT.h`, `CO2_Gadget_Measurements.h`)
- **Web: particles** ([#375](https://github.com/melkati/CO2-Gadget/issues/375), [#170](https://github.com/melkati/CO2-Gadget/issues/170)): with a particle sensor, the home page has a card with PM1, PM2.5, PM4 and PM10, and the status page lists them. PM2.5 has the same colours as on TFT displays. Without a CO₂ sensor, PM2.5 is the main value of the home page. `/getLiveData` returns the new values and leaves out those without a sensor: `co2` is no longer there if there is no CO₂ sensor. (`CO2_Gadget_WIFI.h`, `webserver/index.html`, `webserver/index.js`, `webserver/status.html`, `webserver/status.js`, `webserver/style.css`)
- **Web: the home page follows the values of the TFT display** ([#375](https://github.com/melkati/CO2-Gadget/issues/375)): the main value chosen in Preferences → Display is the big one, and the left, center and right ones come next in that order. The other measurements are still there, smaller, below them. With the default settings, and on boards without a TFT display, the page is the same as before. Without a reading, the gauges no longer have a status color. `/getLiveData` gives the choice in `shown`. (`CO2_Gadget_Measurements.h`, `CO2_Gadget_WIFI.h`, `webserver/index.*`, `webserver/style.css`)
- **Thresholds: PM2.5 counts too** (#170): when the thresholds of the display, MQTT or Bluetooth (BTHome) hold back an update, a change of 5 µg/m³ in PM2.5 also lets it through. (`CO2_Gadget_Sensors.h`, `CO2_Gadget_TFT.h`, `CO2_Gadget_MQTT.h`, `CO2_Gadget_BLE.h`)

### Changed
- **TFT displays: white without a reading** (#335): a measurement without a reading, such as PM2.5 while its sensor starts or after it stops, had the colour of a value of 0: green, as if the air were good. Now it is white. (`CO2_Gadget_Measurements.h`, `CO2_Gadget_TFT.h`)
- **TFT displays: "PM 2.5" next to the big PM2.5 value** (#335): it only said "PM", which could also be PM1, PM4 or PM10. Now it says "PM" and, below, "2.5". (`CO2_Gadget_TFT.h`)
- **`esp32dev_ST7789_240x320`: no `.local` address**: mDNS is off on this board to free 26 KB of flash, which the new sensors need. Open its web page with the IP address. (`platformio.ini`)
- **Firmware built without C++ exceptions** (#366): it takes 138 to 148 KB less flash, depending on the board, with the same RAM. The TTGO T-Display boards go from 14 KB free to 161 KB. Code or libraries with `try`, `catch` or `throw` no longer compile; [Build Configuration](docs/build-configuration.md#c-exceptions) says how to enable them again. (`platformio.ini`)
- **Screenshots only on boards where they come out right**: the new build flag `SUPPORT_SCREENSHOT` enables the `/screenshot` page and its endpoints. It is on for the TTGO T-Display boards and off for the T-Display-S3, whose captures had garbage and wrong colours, and for `esp32dev_ST7789_240x320`, not tested yet. Boards without it save some flash. (`platformio.ini`, `CO2_Gadget_TFT.h`, `CO2_Gadget_WIFI.h`)
- The 20-pixel font of the TFT displays had 75 of its 170 characters twice. Without the copies, the firmware takes 14 KB less flash and the text looks the same. (`FontNotoSansBold20.h`)

### Removed
- **API: `/setPreferencesValue`**: it answered OK, but stored whole numbers with a type that the firmware does not read, so the setting did not change. Use [`/savePreferences`](docs/api-reference.md#save-multiple-preferences-post) instead, which also accepts a single setting. The web pages did not use it. (`CO2_Gadget_WIFI.h`, `CO2_Gadget_Preferences.h`)
- **API: `/getCircularBufferConfig` and `/updateCircularBufferConfig`**: the second one changed the history of the charts until the next restart, without checking the values, and some of them restarted the device. The web pages did not use them. The history stays as it was by default: one value per minute, 24 hours. (`CO2_Gadget_CircularBufferManager.h`, `CO2_Gadget_WIFI.h`)

### Fixed
- **Temperature in Fahrenheit in low power mode** (#422): the setting and the converted value were lost on deep-sleep wakes, so displays fell back to Celsius or showed 0.0F. Now the setting is kept in RTC memory and the conversion is done from the reading wherever it is shown. (`CO2_Gadget.ino`, `CO2_Gadget_Sensors.h`, `CO2_Gadget_DeepSleep.h`, `CO2_Gadget_Measurements.h`, `CO2_Gadget_OLED.h`, `CO2_Gadget_EINK.h`, `CO2_Gadget_TFT.h`)
- **OLED displays** (#417): the main screen shows the correct Fahrenheit value. Time To Off puts the panel in power-save mode. Buttons, the menu and new notices wake it again.
- **Restarts while the web server was in use**: with Bluetooth on, the ESP32 could stop for 5 seconds and restart while it sent a page or stored a file, for example when installing several screens in a row. The web server read or wrote the flash from one core while the main loop updated the Bluetooth data from the other one, and each waited for the other. Now both run on the same core. (`platformio.ini`)
- **E-ink startup logo** (#409, by @Tazmania0): keep the splash screen visible for at least seven seconds after its refresh, without blocking startup or delaying deep-sleep wakes. (`CO2_Gadget_EINK.h`)
- **Opening a page for the first time could leave the device without memory**: with an empty browser cache, the free heap went down to 9 KB, and the device could restart or stop answering on the network. Now the device sends less data at once, keeps the files open for less time and does not start a response without enough free heap, and the pages run two requests at a time at most and do not repeat those for the features. A page also recovers by itself when the connection of its script or its styles is cut: before, it stayed half loaded. (`CO2_Gadget_WIFI.h`, `webserver/common.js`, `webserver/*.html`)
- **TFT displays: 100% of humidity was cut** (#335): the last pixels were outside the display when it was the value on the right. (`CO2_Gadget_TFT.h`, `docs/screens/examples/`)
- **The screen did not say that the device was waiting for the sensor**: until the first reading, which can take minutes with a long measurement interval, OLED and e-ink displays stayed on the boot logo and TFT displays showed a screen without CO₂. Now they show "Waiting for the first reading", also after selecting another sensor, until there is a reading or the "No sensor data" notice. TFT and OLED displays add the time elapsed. On TFT displays, the countdown of a calibration no longer clears the whole screen every second. (`CO2_Gadget.ino`, `CO2_Gadget_TFT.h`, `CO2_Gadget_OLED.h`, `CO2_Gadget_EINK.h`)
- **`/settings?MeasurementInterval=N` did not save the interval**: it was lost on the next restart. Now it is saved, and values that the connected sensor does not support answer 400: 2 to 1800 s for the SCD30, 5 to 3600 s for the SCD4x, 2 to 600 s for the CM1106 and 2 to 3600 s for the others. The preferences page and `/savePreferences` have the same limits, and `/getActualSettingsAsJson` gives them in `measurementIntervalMin` and `measurementIntervalMax`. An interval already stored out of these limits changes to the nearest one. The [REST API](docs/api-reference.md#change-a-setting-get) documentation now lists the parameters that `/settings` really has. (`CO2_Gadget_Sensors.h`, `CO2_Gadget_Preferences.h`, `CO2_Gadget_WIFI.h`, `webserver/preferences.*`)
- **`/settings`: requests with missing or wrong parameters**: sending only one or two of `showTemp`, `showHumidity` and `showBattery` read parameters that were not there, which could restart the device; now only those sent change. `SetVRef` applies the new value instead of the previous one. `setDisplayBrightness` answers 400 to values out of range: 1 to 16 on the T-Display-S3 and 1 to 255 on the other TFT and OLED boards. A request without any known parameter answered 501 and now answers 400. The [REST API](docs/api-reference.md) documentation also has the right replies of `/pingServer`, `/getVersion` and `/getBTHomeBindKey`. (`CO2_Gadget_WIFI.h`)
- **Web: Save gave no confirmation**: in the preferences and low power pages, the message shown when saving had lost its text, and nothing told that the device had not answered. Now the pages say whether the settings were saved. Restore reminds you to press Save and rejects a file that is not valid, and Restart tells whether the device has accepted it: `/restart` now sends its reply before restarting. (`CO2_Gadget_WIFI.h`, `webserver/common.js`, `webserver/preferences.js`, `webserver/low_power.js`)
- **API: `/goLowPower` did not answer**: the device went to sleep before sending the reply. Now it sends the reply first. (`CO2_Gadget.ino`, `CO2_Gadget_WIFI.h`)
- **Web: "Auto Self-Calibration" was not saved**: the preferences page sent it with a name that the firmware does not know, so the checkbox went back to its previous state after saving, and restoring a backup did not recover it. Backups made before also restore it now. (`webserver/preferences.html`, `webserver/preferences.js`)
- **Auto Self-Calibration did not reach the sensor until the next start**: when it was changed in the web preferences or in the menu of the device, it was only stored. Now the sensor gets it at once, or when the menu is closed. After waking an SCD30 in low power mode with the button, it gets it on the next timer wake. Tested with an SCD40, not with an SCD30 or an MH-Z19. (`CO2_Gadget_Sensors.h`, `CO2_Gadget_DeepSleep.h`, `CO2_Gadget.ino`)
- **Colour of the CO₂ in low power mode**: on the wakes, TFT displays used the default thresholds (700 and 1000 ppm) instead of the ones set by the user. (`CO2_Gadget.ino`)
- **First sensor reading on cold boot** (#395, by @Tazmania0): High Performance Mode and the interactive period before the first deep sleep poll SCD30 and SCD4x sensors promptly after warm-up, for up to 30 seconds from sensor initialization. After the first reading or timeout, polling uses the configured interval. (`CO2_Gadget_Sensors.h`)
- **BTHome: no repeated restart attempts while waiting for a valid measurement** (#395, by @Tazmania0): retry only when there is data to advertise or the shared advertiser is needed by Sensirion BLE. (`CO2_Gadget_BTHome.h`)
- **Web: wrong times in the charts**: every point counts as one minute, but it took until the first reading after that minute, so the oldest points of a 24-hour chart could be about two hours off, or more with a measurement interval over 60 s. Now every point lasts exactly one minute. (`CO2_Gadget_CircularBufferManager.h`, `webserver/charts.js`)
- **Web: errors saving the preferences were not reported** (#366): `/savePreferences` always answered 200. Now it answers 500, and the web pages show an error, if the storage cannot be opened or the BTHome key is not valid. (`CO2_Gadget_Preferences.h`, `CO2_Gadget_WIFI.h`)
- **MH-Z19 and Senseair S8 did not use the UART pins of the documentation** (#170): on the T-Display-S3, the LilyGO T5 and T7 e-ink boards and `esp32dev_ST7789_240x320`, the firmware used GPIO 17/16, which on some of them belong to the display or the LED. Now they use the RX/TX pins of the [pinout](docs/hardware-pinout.md), as the CM1106 already did on all but the T-Display-S3. If you had connected one of these sensors to GPIO 17/16, move it to those pins. Not tested on hardware. (`CO2_Gadget_Sensors.h`, `platformio.ini`)
- **Low power page: the Bluetooth and MQTT thresholds were swapped**: what was set in the Bluetooth tab was applied to MQTT, and the other way round. The saved thresholds keep working as they did, but now each one is shown in its own tab: check them if you had set any. (`webserver/low_power.js`)
- **Thresholds: "Apply threshold only in low power mode" did nothing**: the option was saved but never checked, so the thresholds also held back the display, MQTT, Bluetooth and ESP-NOW in high performance mode. It is on by default: to keep using the thresholds of an output in high performance mode, turn it off in the low power page. (`libs/CO2_Gadget_Thresholds/`, `CO2_Gadget_Sensors.h`, `CO2_Gadget.ino`, `webserver/low_power.html`)
- **LilyGO T5: the button did not wake the device up in low power mode**: the only way to open the web page was to reset it, which also set the uptime to 0. The button on GPIO39 now wakes it up. (`CO2_Gadget_DeepSleep.h`, `platformio.ini`)
- **Web: saving before the settings had loaded erased them**: in the low power page, pressing Save when the device had not answered yet, or had failed to, stored all the thresholds as zero and disabled; the preferences page had the same problem. Save, and Backup in the preferences page, now stay disabled until everything has loaded, and if it cannot be loaded the page says so and offers a retry. (`webserver/common.js`, `webserver/low_power.js`, `webserver/preferences.js`, `webserver/style.css`)
- **Web: the ESP-NOW options were always hidden**: the pages looked for the feature with a different name from the one the device sends, so firmware built with `SUPPORT_ESPNOW` showed it as not supported, hid its options in the preferences and low power pages, and disabled its thresholds when saving the low power page. Enabling ESP-NOW in the preferences now also shows its settings at once. (`webserver/common.js`, `webserver/preferences.js`)
- **A particle sensor could hide the CO2 sensor** (#170): with an SCD30 and an SPS30, for example, the model of the CO2 sensor was not recognized, so a calibration did not wait for stable readings and low power mode did not handle the sensor. The same happened with other sensors, such as a BME280. (`CO2_Gadget_Sensors.h`)
- **A particle sensor that stopped was still published** (#170): its values were sent as 0 µg/m³, or as the last ones. After 3 measurement intervals without a new reading (90 s at least), MQTT now sends `None`, the TFT display shows `--` and BTHome leaves them out. An SPS30 that lost its power for a moment is started again. (`CO2_Gadget_Sensors.h`, `CO2_Gadget_MQTT.h`, `CO2_Gadget_Measurements.h`, `CO2_Gadget_TFT.h`)
- **Low power mode: the fan of the SPS30 and SEN5x kept running during deep sleep** (#170). It is now stopped. (`CO2_Gadget_DeepSleep.h`, `CO2_Gadget_Sensors.h`)
- **Home Assistant could miss the particle sensor** (#337): if the device connected to MQTT before the first particle reading, PM1.0, PM2.5, PM4.0 and PM10 were not announced until the next restart. (`CO2_Gadget_MQTT.h`, `CO2_Gadget_Sensors.h`)
- **SN-GCJA5: PM4.0 was published as 0** (#170): this sensor does not measure it, so it is no longer sent by MQTT or BTHome. Not tested on hardware. (`CO2_Gadget_MQTT.h`, `CO2_Gadget_BTHome.h`)
- **SEN5x**: it was detected but never started measuring, PM10 had the value of PM4.0 (#336), and it could spoil the temperature and humidity of the CO2 sensor. Not tested on hardware. (`platformio.ini`)
- **Low power mode: the display went off as soon as it was drawn**: on TFT and OLED displays, "Momentary Display on Wakeup" did not keep the values on for 3 seconds, because the counter of cycles was reloaded before checking it. With the option off, TFT displays no longer flash on a wake. (`CO2_Gadget_DeepSleep.h`)
- **Low power page: the "Threshold Options" tabs did not work as tabs**: the panels of all the enabled outputs were shown one below another, and clicking the name of a tab enabled or disabled its thresholds. Now a tab only changes the panel shown, a green dot marks the outputs with thresholds enabled, and the checkbox to enable them is inside each panel. (`webserver/low_power.*`, `webserver/style.css`)
- **Web: no readings with firmware older than the web files**: the home and status pages ask for each value separately when the firmware does not have `/getLiveData`, but they only did it on a 404 answer and the firmware answers 400 to unknown addresses. (`webserver/index.js`, `webserver/status.js`)
- **Preferences: the low power notice opened the Bluetooth guide**: its documentation link now opens the low power guide. (`webserver/preferences.html`)
- **Screenshot: an incomplete image could be given as good**: any file larger than 0 bytes was accepted, so a capture cut short by a full filesystem was offered as valid. It now needs enough free space to start and the exact size at the end, and reports the error otherwise; `/screenshot.bmp` answers 404 unless there is a finished capture. The image also stayed on the device after downloading it (65 to 154 KB of a 300 KB partition on most boards); the screenshot page now keeps it in the browser and deletes it from the device. (`CO2_Gadget_TFT.h`, `CO2_Gadget_WIFI.h`, `webserver/screenshot.html`)

## [0.18.000-beta] - 2026-12-25

### Added
- **Selectable 16×16 display icon sets** (`CO2_GADGET_ICON_SET=1..4` in `platformio.ini`, default `1`, or `2` on e-ink, where strokes 1 pixel wide look pale): redesigned cohesive icons for BLE, BTHome, WiFi (full/med/low/empty), MQTT, ESP-NOW, USB, temperature, and humidity in four compile-time styles (`1`=Minimal Line, `2`=Solid Bold, `3`=Color-Coded, `4`=Tech Instrument) with zero extra memory overhead. (`icons.h`, `CO2_Gadget_TFT.h`, `CO2_Gadget_EINK.h`)
- **Own temperature offset for low power mode** (#352): asleep, the device heats up less, so the offset adjusted with it always on subtracted too much: the temperature was about 4 to 5 °C too low on the two boards checked, and the humidity too high. "Offset in Low Power Mode" in the web preferences (`tempOffsetLP`) and "LowPwr" in the temperature menu set another one. Until it is set, the normal offset is used in both modes, as before. A temperature offset changed from the menu is now sent to the sensor when the menu is closed, not on every step. (`CO2_Gadget_Sensors.h`, `CO2_Gadget_DeepSleep.h`, `CO2_Gadget_Preferences.h`, `CO2_Gadget_Menu.h`, `webserver/preferences.*`)

### Changed
- **ElegantOTA pinned to 4.0.0**: it had no version in `lib_deps`, so builds of different boards could use different major versions (3.1.7 and 4.0.0 were found side by side). 4.0.0 checks the MD5 digest of the uploaded image and requires ESPAsyncWebServer 3.12 or later. OTA tested on three boards, receiving with both 3.1.7 and 4.0.0. (`platformio.ini`)
- **The screenshot page is now one of the web files** (`/screenshot`, TFT displays): it was built into the firmware, which no longer fitted in its partition on `esp32dev_ST7789_240x320`. This frees about 5 KB of flash on TFT displays. When updating by OTA, update the web files too, or the page is not found. (`CO2_Gadget_WIFI.h`, `webserver/screenshot.html`)
- **README: particulate sensor support corrected**: it listed Plantower, SDS011, IKEA Vindriktning and UART SPS30/SN-GCJA5 as auto-detected, but only I²C PM sensors are detected today, and PM values are not shown on the display or in the web UI. UART PM sensors are now marked as planned. (`README.md`)

### Fixed
- **Web installer: the old firmware could keep running after installing a new one**: on devices updated by OTA before, the installer wrote the new firmware in one slot while the device went on starting from the other one, unless the flash was erased. The installer now also selects the slot that it writes. Checked on a T-Display S3. (`release3.yml`, `release3_beta.yml`)
- **The last reading was repeated forever when the CO2 sensor stopped**: if an I2C sensor (seen with an SCD41) stopped giving new readings, for example because of a loose wire, the device kept showing and publishing the last value as if it were recent. Now only new readings are used. After 3 measurement intervals without one (90 s at least; in low power mode, 3 sleep intervals), the displays show "No sensor data", the web page shows `--` and leaves a gap in the chart, the outputs are turned off, and BLE and BTHome stop advertising (in low power mode, from the first wake without a reading). MQTT sends `None` as CO2, temperature and humidity, which Home Assistant shows as unknown, and `No sensor data` in `status`, and goes on sending the system data. This also covers the UART sensors. In normal mode, a silent SCD40 or SCD41 is started again after 30 s, and then at most once a minute, with its altitude, temperature offset and ambient pressure, because after a power cut it stays idle. Update the web files too: with the old ones, the web page shows a CO2 of 0 as "Excellent". (`CO2_Gadget.ino`, `CO2_Gadget_Sensors.h`, `CO2_Gadget_DeepSleep.h`, `CO2_Gadget_MQTT.h`, `CO2_Gadget_BLE.h`, `CO2_Gadget_BTHome.h`, `CO2_Gadget_Outputs.h`, `CO2_Gadget_CircularBufferManager.h`, `webserver/`)
- **A second calibration request could use the value of the first one**: when it arrived while another calibration was waiting for stable readings, it was applied later with the value of the first one, or lost if the device was about to go to deep sleep. Now the last request replaces the one that is waiting. (`CO2_Gadget.ino`, `CO2_Gadget_DeepSleep.h`, `CO2_Gadget_Preferences.h`)
- **MQTT readings lost on timer wakes in low power mode** (#359): some wakes delivered only the CO2, or nothing, because the radio was turned off a fixed time after publishing, whether or not the messages had arrived. If the Wi-Fi lost one packet, TCP had no time to repeat it. The device now waits for the broker to close the connection, which confirms that it has everything, before it turns the radio off. It usually takes 0.1 to 0.3 s, and up to 4 s if a packet has to be repeated.
- **MH-Z19, Senseair S8 and CM1106: calibration value and result were not the real ones**: the MH-Z19 and the S8 always calibrate to 400 ppm, but the web page, the screen and the API showed the requested value (415 by default). They now show 400, and values above 450 ppm are rejected. The CM1106 accepts up to 1500 ppm: higher values were never sent. The result was always `ok` for the three sensors; now the reply is checked, and the new result `unverified` is used when the sensor does not confirm it (always with the MH-Z19). `/getCalibrationStatus` adds `calibrationMinPpm`, `calibrationMaxPpm` and `calibrationFixedPpm`. The calibration dialog in Preferences now shows the reply of the device, which was never displayed. Not tested with these sensors. (`CO2_Gadget.ino`, `CO2_Gadget_WIFI.h`, `webserver/calibration.js`)
- **Senseair S8 and CM1106 were not identified**: the firmware looked for other names, so it treated them as an unknown sensor and calibrated them right away, without waiting for stable readings. With an MH-Z19, S8 or CM1106, another sensor such as a BME280 could also prevent it. (`CO2_Gadget_Sensors.h`)
- **E-ink: pale icons and digits with grey and black parts**: on the DEPG0213BN (LilyGO T5 and WeAct), every partial refresh made the black pixels that did not change a bit paler, so icons, units and the common parts of the old and new digits turned grey next to the black ones just drawn. With the panel at about 28 °C or more it was much worse, because its factory settings replaced the ones for partial refreshes. Those pixels are now reinforced on every partial refresh, at any temperature. Besides, in normal mode no e-ink screen was ever fully refreshed after start-up: now it is once every 30 partial refreshes (the screen flashes for about 4 seconds on the DEPG0213BN). The number can be changed at build time with `EINK_FULL_REFRESH_EVERY`. (`CO2_Gadget_EINK.h`)
- **Calibration waited when it was not needed, and could be applied in changing air** (#41, #289): it always waited 2 or 3 minutes (20 for the MH-Z19) after the request, even with the sensor in stable air for hours, and then it was applied even if the CO2 was still changing, for example just after taking the device outdoors. Now the readings before the request count: it is applied right away if they are stable, waits if they are not, and is cancelled if they do not settle (after 15 minutes with most sensors). The web page and the screens say so. In low power mode, the SCD30 is no longer reset while it waits, and the result is kept during deep sleep. `/getCalibrationStatus` adds `calibrationAir`, `calibrationSpreadPpm`, `calibrationDriftPpm`, `calibrationMaxWaitSeconds` and `calibrationFailReason`. (`CO2_Gadget_Calibration.h`, `CO2_Gadget.ino`, `CO2_Gadget_DeepSleep.h`, `webserver/calibration.*`)
- **A calibration looked like it did nothing**: it is applied only after a warm-up of about 2 minutes (about 20 for the MH-Z19), and nothing said so. The calibration page now says how long it takes, shows a countdown and the result, and TFT, OLED and e-ink screens show a notice while it runs (normal mode; e-ink shows the approximate duration instead of a countdown). `/getCalibrationStatus` adds `calibrationDurationSeconds`, `calibrationRemainingSeconds` and `calibrationResult`. (`CO2_Gadget.ino`, display headers, `CO2_Gadget_WIFI.h`, `webserver/calibration.*`)
- **SCD40/SCD41 automatic self-calibration took too long in normal mode** (#250): with the automatic calibration on (it is off by default), its periods were scaled to the sleep time in every mode, although only the SCD41 in low power mode (single shots) needs it. With the default 60 s the sensor waited 840 hours of operation instead of 156 between calibrations. Normal mode, and the SCD40 in any mode, now use Sensirion's default periods. Changing the power mode from the serial menu updates them. The CanAirIO library is now pinned by commit. (`CO2_Gadget_Sensors.h`, `CO2_Gadget_Menu.h`, `platformio.ini`)
- **SCD40/SCD41 measured every 5 s instead of the configured interval**: in normal mode the sensor library set a 5 s sample time when it started the SCD4x, after CO2 Gadget had applied the measurement interval, so the setting only took effect once it was changed again from the web or the menu. The interval is now applied again after the sensor is detected. (`CO2_Gadget_Sensors.h`)
- **WiFi never reconnected after it was troubled or turned off**: `disableWiFi()` stops the radio with `esp_wifi_stop()`, but the Arduino core still reports `WIFI_STA`, so the later `WiFi.mode(WIFI_STA)` did nothing and `WiFi.begin()` failed silently. After an access point outage longer than about 30 s, or after turning WiFi off and on again from the menu, the device stayed offline until it was restarted. The radio is now started again before connecting and before initializing ESP-NOW. (`CO2_Gadget_WIFI.h`, `CO2_Gadget_ESP-NOW.h`)
- **WiFi watchdog stuck disconnected without `troubledWIFI`** (#330): recover when the station stays disconnected after non-reconnectable disconnect reasons (e.g. `WIFI_REASON_AUTH_FAIL` or `WIFI_REASON_ASSOC_LEAVE`) or a failed reconnect attempt, avoid duplicate `WiFi.onEvent()` callback registration across `connectToWiFi()` retries, drop the redundant `WiFi.disconnect()` before `WiFi.reconnect()`, and draw an orange border on the TFT WiFi icon while disconnected outside deep sleep timer wakes. (`CO2_Gadget_WIFI.h`, `CO2_Gadget_TFT.h`)
- **Unified `iconBTHome` bitmap polarity**: aligned `iconBTHome` with the rest of the 1-bit status icons (`active_bit = 0`), fixing inverted rendering on TFT displays and updating E-Ink to `drawInvertedBitmap`. (`icons.h`, `CO2_Gadget_EINK.h`)
- **Altitude changes were only applied after a restart**: a new altitude saved from the web UI or set in the menu was stored, but not sent to the CO2 sensor. It is now applied right after saving, or when the menu is closed, and only if it changed. After waking an SCD30 device with the button in low power mode, it is applied on the next timer wake, so the sensor is not reset. (`CO2_Gadget.ino`, `CO2_Gadget_Sensors.h`)
- **Power mode saved from the web UI was only applied after a restart**: with low power mode turned on, the device did not go to deep sleep and queried the SCD41 on every loop, filling the serial log with `SCD4x getFeatures error: 268`. With it turned off, the device still went to sleep once and then restarted. The new mode now takes effect right after saving, as it already did from the serial menu. Changing to high performance after waking the device with the button now starts the CO2 sensor too. (`CO2_Gadget.ino`, `CO2_Gadget_Menu.h`, `CO2_Gadget_Preferences.h`, `CO2_Gadget_Sensors.h`)
- **SCD30 lost its altitude and temperature compensation in low power mode**: every timer wake set both offsets to 0 in the sensor, which keeps them in its permanent memory. CO2 was not corrected for altitude while in low power mode. The configured values are now kept during deep sleep and applied on every wake. (`CO2_Gadget_DeepSleep.h`, `CO2_Gadget_Sensors.h`)
- **SCD30 was reset on every wake in low power mode**: the sensor needs several minutes to apply its temperature offset fully, so temperature read several degrees too high and humidity too low, CO2 was read before it settled, and the first wake could end without data. The measurement made during deep sleep is now read without resetting the sensor, which also keeps the device awake for less time. If there is none ready, that reading is skipped, and the sensor is reset only when two in a row fail. The reset also wrote settings to the permanent memory of the sensor on every wake: now they are sent only when they change. (`CO2_Gadget_DeepSleep.h`)
- **SCD30 temperature offset stored 100 times too small at start-up**: when the value in the sensor was not the configured one, 14.4 °C was sent as 0.14 °C on every boot. Changing the offset from the web or the menu did store it correctly. Temperature and humidity will change on devices with an SCD30 and an offset configured: check that the offset is still the right one. (CanAirIO library, `platformio.ini`)
- **SCD40/SCD41: crash when going back to sleep after a button wake**: in low power mode, waking the device with the button and letting it go back to sleep made it panic (`LoadProhibited`) and restart, because the sensor driver had not been started in that wake. It is now started before the sensor is prepared for sleep. (`CO2_Gadget_DeepSleep.h`)
- **CO2 and temperature of 0 published in low power mode**: when a timer wake had no sensor reading, MQTT sent CO2, temperature and humidity as 0 and turned the green alarm on, and the TFT and e-ink displays could show 0. This always happened with the SCD40 on the first wake after a restart, because its measurement was started again and the reading was lost. That reading is now used. With any sensor, a wake without a reading only sends the system data (uptime, battery, etc.) and leaves the display for the next wake. (`CO2_Gadget_DeepSleep.h`, `CO2_Gadget_MQTT.h`)
- **ESP-NOW: nothing was sent on timer wakes in low power mode**: with "Send Data via ESPNow on Wakeup" turned on, ESP-NOW was started but the readings were never sent. They are now sent on every wake that connects to WiFi and has a sensor reading, without applying the ESP-NOW thresholds, as MQTT already does. ESP-NOW and "Activate WiFi on Wakeup" must be turned on too. The reading number in the message now keeps counting after deep sleep. Only for builds with `SUPPORT_ESPNOW`, which is off by default. (`CO2_Gadget_DeepSleep.h`, `CO2_Gadget_ESP-NOW.h`)
- **SCD40/SCD41: manual calibration and ambient pressure had no effect in low power mode**: the calibration was never sent to the sensor when the device woke up from deep sleep, although the log said that it had been. The ambient pressure received by MQTT after waking the device with the button was discarded as not supported. Both now reach the sensor. In any mode, the log now shows the correction applied by the sensor, or an error if it rejects the calibration. (`CO2_Gadget.ino`)
- **MQTT alarms stuck at `ON` in low power mode**: the state of the `/green`, `/orange` and `/red` alarms was lost in deep sleep, so a wake could send `ON` but never `OFF`, and the red alarm stayed on after the CO2 went down. The first publication after every wake or restart now sends the three alarms, `ON` or `OFF`, and the hysteresis of the orange and red ones is kept between wakes. (`CO2_Gadget_MQTT.h`)
- **E-ink: speckled digits in low power mode**: on boards with the panel reset on an RTC pin (TTGO T7 environments, GPIO25), the pin was left floating during deep sleep. The panel then lost the previous image, and on the next wake the digits that changed were drawn incomplete, with remains of the old ones, until the next full refresh. The pin is now held high during deep sleep. (`CO2_Gadget_EINK.h`, `CO2_Gadget_DeepSleep.h`)
- **OTA rejected after an interrupted upload**: when a firmware or web files upload was cut off, the next ones failed with the message "No Error" until the device was restarted. An unfinished update is now discarded when a new one starts, if it has received nothing for 3 seconds. (`CO2_Gadget_WIFI.h`)
- **SCD40: temperature offset applied only in part in low power mode** (#358): the sensor applies the offset gradually, over some minutes, and begins again each time its measurement is started, which happened before every sleep. Temperature read too high and humidity too low. The measurement now keeps running while the device sleeps, which also makes each wake about 0.5 s shorter. Temperature and humidity will change on devices with an SCD40 in low power mode: check that the offset is still the right one. The sensor measures about every 30 s, so with a shorter sleep time some wakes have no new reading. If it gives no data for a minute, its measurement is started again. (`CO2_Gadget.ino`, `CO2_Gadget_DeepSleep.h`, `CO2_Gadget_Sensors.h`)
- **WiFi joined the first access point it found, not the strongest one**: with several access points sharing the same network name, the device could join a far one, with a very weak signal, while having another one next to it. Seen on a board with a signal of about -90 dBm, where OTA uploads were cut off. All the channels are now scanned and the access point with the best signal is joined, also when the connection is lost and recovered. Connecting takes 3 to 7 s more, depending on the board. Now and then a scan misses the strongest one and the device joins another. The device still does not change access point while it is connected: after moving it, restart it. Wakes from deep sleep keep the quick scan, to save battery, and so do devices with ESP-NOW turned on, which need the same channel to talk to each other. The serial log now shows the access point and the channel. (`CO2_Gadget_WIFI.h`)

## [0.17.000-beta] - 2026-12-18

### Fixed
- **ESP32-S3 (native USB): the COM port vanished on every deep sleep** (#318), which filled the PC's device manager with connect/disconnect noise and broke the serial monitor and uploads. While a USB host (a PC) is connected the device now stays awake instead of sleeping, and goes back to deep sleep once it is unplugged. A charger, power bank or battery is not a host, so battery behaviour is unchanged. Other boards are not affected. To test deep sleep with the PC connected, build with `-DDEEP_SLEEP_EVEN_WITH_USB`. (`CO2_Gadget_DeepSleep.h`)
- **TFT showed "°F°C" with Fahrenheit selected** (#317): only the selected unit is shown now, and a trailing space overwrites leftover characters when the text gets shorter. (`CO2_Gadget_TFT.h`)

### Changed
- **External power detection on ESP32-S3 (native USB)** (#319): a connected USB host now counts as external power, whatever the battery voltage reads (a LiPo charger limits it to about 4.2 V, which looked like battery power). With no host the voltage criterion applies as before, so chargers and power banks still work. Boards with a USB-UART bridge are unchanged. (`CO2_Gadget_Battery.h`)
- **Bluetooth notice in Preferences**: it blamed Bluetooth for the web interface not responding. Measurements on two boards show that Bluetooth only adds some latency and that the long stalls come from a congested WiFi channel, with Bluetooth on or off. (`webserver/preferences.html`)

## [0.16.033-beta] - 2026-12-16

### Security
- **OTA routes ignored the `activeOTA` preference**: with OTA disabled, `/ota/upload` still wrote the firmware and made it the boot image, so it ran at the next restart. `/update` and `/ota/*` now answer 403 while `activeOTA` is off, the upload is discarded, and the OTA page says that updates are disabled. (`CO2_Gadget_WIFI.h`)

### Fixed
- **Device left the network with several web tabs open**: simultaneous responses exhausted the heap. The web server limits the requests in progress, sends files one at a time, answers 503 (retried by the web UI) while the heap is low, and unchanged files are answered from the browser cache. With Bluetooth on, the web UI can still be slow or stop responding for a while. (`CO2_Gadget_WIFI.h`, `webserver/`)
- **WiFi watchdog**: the gateway is pinged every 30 s. After 3 failures WiFi is reconnected, and after 2 reconnects that do not help the device restarts. (`CO2_Gadget_WIFI.h`)
- **MQTT blocked the device for up to 60 s** with the network or the broker down. Messages due meanwhile are lost. (`CO2_Gadget_MQTT.h`)
- **Panic when drawing the display with very little free heap**. (`CO2_Gadget_TFT.h`)
- **Garbled characters in the web UI**: "CO₂", dashes, ellipses and the minus sign of the UTC offset. (`webserver/`)
- **Web assets prebuild hook** never ran, so `data/` could be out of date. (`tools/prebuild_web_assets.py`)
- **Firmware too big for `esp32dev_ST7789_240x320`**: the build now fails when `firmware.bin` does not fit its partition. (`tools/check_firmware_size.py`)

### Added
- Longest `loop()` time and largest free heap block in the status page and MQTT, with Home Assistant discovery.
- Notice in Preferences that Bluetooth slows down the web interface.

### Changed
- TFT_eSPI fonts that nothing used are no longer compiled, which frees about 18 KB of flash on TFT displays. (`platformio.ini`)

## [0.16.032-beta] - 2026-12-14

### Changed
- License headers unified under GPL-3.0-or-later (README, source headers, contributing guide)

## [0.16.031-beta] - 2026-10-26

### Fixed
- **TFT status icons flicker**: the status-icon strip was cleared directly on the panel (`fillRect` black) before redrawing each icon one-by-one, producing a visible black flash/flicker on every display update. The strip is now rendered into a sprite and pushed in a single atomic operation, eliminating the flicker. (`CO2_Gadget_TFT.h`)
- **CI — PlatformIO 6.2.0 regression**: the workflow installs the latest PlatformIO (`pip install -U platformio`), and 6.2.0 no longer parses library names containing spaces, failing every build with `UnknownPackageError`. Replaced the affected `lib_deps` entries: `https://github.com/neu-rah/ArduinoMenu.git#v4.21.4` (git pin; 4.21.5 would require `streamFlow`), `735` (Battery Sense), `28` (Adafruit NeoPixel).
- **#300 — Firmware hosting migrated to GitHub Pages**: the installer's `.bin` URLs on emariete.com kept returning HTTP 404 (a server-side WordPress issue that persisted despite multiple CI/CD fixes). Beta and stable manifests now reference binaries hosted on GitHub Pages (`melkati.github.io/CO2-Gadget/...`), removing the emariete.com dependency for binary downloads entirely. Removed all FTP upload steps from both `release3_beta.yml` and `release3.yml`.
- **#300 — Definitive root cause: directory permissions**: direct FTP `LIST` confirmed the v0.16.027/028 binaries genuinely existed on the server with correct sizes, yet HTTP still returned 404. Comparison against the stable (non-`/beta/`) folder — which serves `.bin` files fine (HTTP 200) via the same FTP account — pinpointed the difference: the `/beta/` directory was newly created via raw FTP `MKD`, which does not necessarily grant the web server (running as a different user/group) read+execute permission on the directory. Added `SITE CHMOD 755` on each created directory level and `SITE CHMOD 644` on every uploaded file to guarantee they are web-readable, matching the working stable folder's permissions.
- **#300 — follow-up verification**: build and FTP upload both reported success for v0.16.027 (52 uniquely-named files transferred), but the resulting URLs still returned HTTP 404 on emariete.com. Added a temporary direct FTP directory listing right after upload to see the real server-side state, bypassing HTTP/CDN entirely, since `SamKirkland/FTP-Deploy-Action@2.0.0` is documented to sometimes report success despite failing silently.
- **#300 — Fixed flaky binary rename**: the previous fix (v0.16.026) renamed binaries to their versioned manifest filenames in a step placed *after* both `pio run` invocations (firmware + `buildfs`). At least one environment (`esp32dev_ST7789_240x320`) failed with `cp: cannot stat '.pio/build/.../bootloader.bin': No such file or directory` at that point, even though the file was confirmed built moments earlier — likely related to `build_cache_dir = .pio/build` in `platformio.ini` interacting with PlatformIO's caching across the second `pio run -t buildfs` invocation. Binaries are now copied to their versioned names immediately after each build step that produces them (bootloader/partitions/firmware right after `pio run`, spiffs right after `pio run -t buildfs`), before any further build command can run.
- **FTP remote path**: confirmed via direct FTP inspection that the account root is the web server root (`public_html`, not chrooted to the firmware directory); `REMOTE_DIR` now correctly repeats the full `/wp-content/uploads/firmware/CO2-Gadget/...` path, matching the manifests' absolute URLs. Added a permanent, idempotent "ensure remote directory exists" step before upload.
- **index page polling**: dashboard now respects device's `measurementInterval` instead of hardcoded 15s polling. Removed dead code (`setUpdateIntervals`, `updateMeasurementInterval`) with multiple bugs including double ms conversion and missing `clearInterval`. (`webserver/index.js`)
- **savePreferences debug log**: added `WIFI_PRIVACY` guard to `/savePreferences` debug output for consistency with `printActualSettings()` and `onWifiSettingsChanged()` (`CO2_Gadget_WIFI.h:1860`)
- **ESP-NOW peer MAC**: fixed web UI save of peer MAC address — local variable was shadowing the global, causing changes via preferences page to be silently discarded (`CO2_Gadget_Preferences.h:1108`)
- **ESP-NOW MAC validation**: added format validation to prevent out-of-bounds read in `strtoul()` parsing of peer MAC address (`CO2_Gadget_Preferences.h:1111`)

### Docs
- **AI contribution guidelines**: added `docs/ai-guidelines.md` with responsible AI use policy, inspired by OCaml and Django; linked from `README.md`, `docs/contributing.md`, and new `.github/PULL_REQUEST_TEMPLATE.md`

---

## [Unreleased] — v0.16.015-beta (branch: development)

> **Note:** Versioning reset as of 10 May 2026. The previous v0.14.x line is superseded by v0.15.x on this branch.

### Fixed

#### Deep sleep & power
- **#283** — SCD41 low-power sensor readiness: replaced blocking `measureSingleShot(false)` with non-blocking `measureSingleShot(true)` before deep sleep to eliminate hidden 5-second delay; consume prepared measurement immediately on next wake, skipping redundant 5-second light sleep when data is already ready; fall back to fresh measurement when no prepared result exists
- **#283** — CM1106SL-NS RDY polarity fix: corrected active-low RDY wait logic (was waiting while LOW, now waits while HIGH); added 2-second timeout; power-down sensor after communication (EN LOW); validate CO2 > 0 before accepting reading
- **#283** — SCD40/SCD30 readiness optimization: skip readiness wait when data is already available, avoiding unnecessary light-sleep cycles
- **#249** — `measurementInterval` propagation: centralized `applyMeasurementIntervalToSensors()` as single source of truth; web handler now applies changes immediately; RTC persistence (`RTC_DATA_ATTR`) survives deep sleep; CM1106 low-power path receives measurement period; JSON export deduplicated (`measInterval` vs `measurementInterval`)
- **#276** — `sendMQTTOnWake` silently fails when `activeWifiOnWake` is disabled: auto-enable WiFi in `doSavePreferences()` before persisting to NVS
- **SCD41 warmup delay**: added 5-second warmup delay before first `sensors.loop()` call to ensure valid readings on cold boot
- **SCD41 wake reliability** (#266): SCD41 now runs in non-blocking mode on deep sleep timer wakes; `measureSingleShot(false)` starts measurement immediately on wake
- **SCD41 measurements survive deep sleep**: removed `powerDown()` call so SCD41 measurement state is preserved across sleep cycles
- **SCD41 watchdog reset**: interrupt watchdog fed during `scd41HandleFromDeepSleep()` polling loop to prevent spurious resets
- **Deep sleep cycle counters**: reload from NVS on wake; `0` now means "disabled" (was previously ambiguous)
- **WiFi/BLE/MQTT wake flags**: correctly reloaded from NVS on every wake (fixes lost configuration after first sleep cycle)
- **ESP32-S3 deep sleep** (TDISPLAY_S3): fixed deep sleep for ESP32-S3 variant
- **TTGO T-Display power sequencing**: reduced deep sleep current draw; TFT power-on sequencing corrected
- **WiFi credentials**: avoid repeated NVR writes on every wake cycle
- **E-Ink redraw triggers**: fixed redraw not triggering after deep sleep on GDEM0213B74
- **E-Ink partial refresh**: fixed partial refresh behavior on GDEM0213B74
- **E-Ink threshold consumption**: thresholds no longer consumed during BLE download (fixes alert triggering unexpectedly)
- **WiFi radio stop path**: split and stabilized for cleaner shutdown

#### Web UI
- **Charts timeout**: added timeout and `response.ok` check on circular buffer fetch
- **Preferences robustness**: retry with exponential backoff and error banner on load failure
- **Status polling**: separate polling intervals for different data sources; `response.ok` checks added
- **Captive portal polling**: reduced from 1s to 5s to reduce unnecessary traffic
- **Fetch helper**: `fetchWithTimeout` helper applied to all fetch calls for better reliability
- **Navbar consolidation**: unified navbar across all pages; fix status.html structure and missing links in low_power/ota
- **B74 E-Ink forced redraw**: use full refresh instead of partial update for forced redraws

#### Home Assistant MQTT
- **Battery device class**: fixed MQTT battery discovery metadata (`device_class: voltage`)
- **Entity IDs**: fixed Home Assistant MQTT discovery entity IDs

#### Low power mode
- **Binary simplification** (#248): simplified low power mode from 4-mode to binary (`HIGH_PERFORMANCE=0` / `LOW_POWER=1`); removed stale `MEDIUM_LOWPOWER` references throughout codebase
- **Runtime apply**: low power mode changes now applied at runtime without requiring reboot
- **Serial menu**: low power settings moved to dedicated submenu; explicit save required to persist changes

### Added

#### BTHome BLE (Home Assistant)
- **BTHome v2 advertising** (#285, by @Tazmania0) — new BLE protocol independent from Sensirion MyAmbiance. Home Assistant auto-discovers the gadget without MQTT or WiFi.
- **10 selectable measurement types**: CO₂, Temperature, Humidity, Battery (%, mV), Pressure, PM1.0/PM2.5/PM4.0/PM10. Granular selection in Web UI and serial menu with live byte-budget projection.
- **Optional AES-CCM encryption** — 32-hex bind key auto-generated on first boot; configurable via Web UI (Reveal/Copy/Regenerate) and serial menu.
- **Low-power-aware mode** — PM measurements are omitted during deep sleep (fan warm-up incompatible). Pressure on wake requires `SUPPORT_LOW_POWER_PRESSURE`. Selections are retained and resume automatically in HIGH_PERFORMANCE mode.
- **Wake advertisement from deep sleep** — BTHome publishes immediately on timer/sensor wake with whichever sensor data was read (CO₂+temp+hum for SCD sensors, CO₂-only for CM1106/S8).
- **Coexistence with MyAmbiance** — BTHome can run with Sensirion service on or off; when both active, BTHome rides in the scan response.
- **`POST /getBTHomeBindKey` endpoint** — dedicated HTTP endpoint with confirmation prompt and no-store headers to reveal the bind key when encryption is active.
- **TFT/E-Ink status icon** — 16×16 BTHome icon in the status icon strip.

- **Firmware build date/time in web UI**: version string now includes build timestamp (`/status` endpoint)
- **TFT screenshot capture**: new web endpoint `GET /screenshot` returns PNG screenshot of the display

### Changed

- **Web UI**: comprehensive GUI refactor — navbar restructure, responsive gauges, CO2 color unification, low power & WHO presets in preferences
- **Large-screen dashboard**: fluid layout for wide screens; unified Charts toolbar
- **Charts export**: CSV and JSON export now available directly from Charts page
- **Calibration live readings**: CO2 gauge shows live readings during calibration flow
- **Low power mode display text**: corrected text on status page for low power mode
- **Serial menu editing**: improved flow for editing low power settings; defer persistence to save action
- **Uptime retention**: uptime now retained across deep sleep cycles (not reset on wake)
- **RSSI cache**: WiFi RSSI cached in RTC memory for low-power display updates
- **BLE advertisement sampling**: Sensirion BLE advertisement sample primed for faster first reading

---

## v0.15.000 — 10 May 2026 (branch: modernization/v2)

> Major recovery and modernization sprint after ~20 months of accumulated work in side branches, 18 closed issues, a complete web UI redesign, and BLE reactivation.

### Added

#### Web UI — Apple-inspired redesign
- Full dark/light mode with CSS custom properties (`--bg`, `--surface`, `--text`, `--accent`, etc.)
- Premium card-based layout with subtle shadows and border-radius throughout
- Animated theme toggle button (sun/moon) persisted via `localStorage`
- Responsive design improvements for mobile (hamburger nav on small screens)
- SVG inline tooltip icons — consistent blue (#0071E3) across all pages, no emoji rendering artifacts
- Colored feature badges on status page (green/yellow/red based on feature state)
- Preferences page: gear icon in navbar instead of text link; OTA moved to a "Maintenance" card inside Preferences
- Status page: value+unit wrapped in single `<span>` for correct alignment

#### Web UI — New pages
- `charts.html` — Real-time circular buffer data visualization with:
  - Responsive Chart.js graphs (CO2, temperature, humidity)
  - Date/time range filter
  - CSV and JSON data export
  - Cache-busting JavaScript loading
- `calibration.html` — Dedicated calibration page with:
  - Live CO2 readings display
  - Forced Re-Calibration (FRC) form with 400–2000 ppm validation
  - Current `pendingCalibration` status indicator
  - Navbar link from all other pages

#### Firmware — Features
- **Deep sleep / Low power mode** (`CO2_Gadget_DeepSleep.h`): full deep sleep cycle management, wake-up reason tracking, boot/wake time counters
- **Battery detection** (`CO2_Gadget_Battery.h`): improved threshold calculation with voltage hysteresis; `hasBattery` / `workingOnExternalPower` logic
- **Low power web page** (`webserver/low_power.html`): 4-tab interface (Display, Bluetooth, MQTT, ESP-NOW) for threshold configuration
- **ThresholdManager** (`libs/CO2_Gadget_Thresholds/`): NVS-persisted per-output thresholds (absolute + percentage) for CO2, temperature, humidity
- **Wake display on CO2 alert** (`wakeDisplayOnCO2Alert`): automatically wakes display when CO2 rises above orange threshold; hysteresis prevents repeated wakes
- **e-Ink redraw fixes**: `cyclesToRedrawDisplay` / `cyclesLeftToRedrawDisplay` split and cleaned; no longer saved to NVS on every cycle
- **Display reverse on wake**: display orientation restored correctly after deep sleep wake
- **Low power icon** in web server navbar
- **Threshold-gated publishing** (#212): `ThresholdManager.evaluateThresholds()` suppresses MQTT/BLE/ESP-NOW publishes when values haven't changed enough
- **SPS30 particulate sensor** (#97): PM1.0–PM10 published via MQTT with Home Assistant discovery
- **Unified outputs** (#176): `CO2_Gadget_Outputs.h` — single include for Buzzer, Neopixel, GPIO relay outputs
- **GxEPD2Out ArduinoMenu driver** (#225): Menu now works on e-ink displays
- **Show/hide status icons** (#237): `showStatusIcons` preference for TFT/OLED/e-ink
- **BLE re-enabled**: `SUPPORT_BLE` reactivated with `melkati/arduino-ble-gadget#historyInterval-v2`
- **SCD4x calibration via BLE**: FRC command handled over BLE from MyAmbiance App
- **WiFi settings via BLE**: SSID/password changeable from MyAmbiance App

#### e-ink boards
- New board support: WeAct DEPG0213BN, GxEPD2_290_BS
- New logo and icon for e-ink splash screen
- Font size and alignment improvements

#### Infrastructure
- Migrated to ESP32Async ecosystem: `AsyncTCP @ ^3.4.10`, `ESPAsyncWebServer @ ^3.11.0`
- ElegantOTA with async mode (`-DELEGANTOTA_USE_ASYNC_WEBSERVER=1`)
- ArduinoJson pinned to `7.0.1`; ArduinoMenu pinned to `4.21.4`
- C++17 enabled (`-std=gnu++17`)

### Fixed

- **#219** — iOS CNA could not load `index.html.gz`: `serveGzippedFile()` detects iOS User-Agent and serves uncompressed fallback
- **#90** — MQTT topic length: direct-to-`JsonDocument` approach; pool size 1024 → 4096 bytes
- **#218 / #223** — T-Display S3 backlight: DW8904 complete shutdown via EN pin; wake restores prior brightness
- **#80** — Display staying off on CO2 alert: `wakeDisplayOnCO2Alert` triggers wake at orange threshold
- **#237** — Status icons not hideable: `showStatusIcons` preference implemented
- MQTT icon reversed logic fixed (was showing when inactive)
- Serial menu unresponsive with e-ink displays fixed
- SCD30 deep sleep re-initialization fixed (`initialized` made `static`)
- Captive portal web server not starting after button-press wake fixed

### Changed

- Navbar updated: Preferences via gear icon, Charts and Calibration added
- `#include "CO2_Gadget_Outputs.h"` replaces dual Neopixel + Buzzer includes
- `-fpermissive` compiler flag removed
- T-Display S3 port updated to COM17

### Documentation (emariete.com blog)

New and updated pages in the CO2 Gadget category:

- **Migration guide (post 243097)** — step-by-step instructions for users coming from CO2 Easy to CO2 Gadget, covering hardware, firmware flashing, and preference migration.
- **Why CO2 Gadget? (post 243103)** — feature comparison and rationale for choosing CO2 Gadget over alternatives; explains sensor coverage, connectivity options, and Home Assistant integration.
- **FAQ (post 243105)** — frequently asked questions covering installation, calibration, MQTT discovery, BLE pairing, and troubleshooting.
- **Hub page (post 238964)** — restructured with 1-click install entry point and unified navigation.
- **Guides enhanced** — BLE, WiFi, MQTT, Low Power, ESP-NOW, BTHome, Sensores, Web UI, Salidas, and Instalación guides reviewed and updated.
- **Reusable block 242122 (stable install table)** — pending: it still reads the v0.014.006 manifests from emariete.com, while `release3.yml` publishes at the root of `gh-pages`. Switch it with the next stable release (see "Stable Releases" in `docs/contributing.md`).

---

## [0.14.006] — Oct 2024

Last stable release on `master` before the modernization sprint.

- Previous stable baseline
- BLE support active (older arduino-ble-gadget API)
- No deep sleep / low power
- Basic web UI (no charts, no calibration page)
- No ThresholdManager
- AsyncWebServer 2.x ecosystem
