/*****************************************************************************************************/

// ▐▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▌
// ▐       ____ ___ ____     ____           _            _        ▌
// ▐      / ___/ _ \___ \   / ___| __ _  __| | __ _  ___| |_      ▌
// ▐     | |  | | | |__) | | |  _ / _` |/ _` |/ _` |/ _ \ __|     ▌
// ▐     | |__| |_| / __/  | |_| | (_| | (_| | (_| |  __/ |_      ▌
// ▐      \____\___/_____|  \____|\__,_|\__,_|\__, |\___|\__|     ▌
// ▐                                          |___/               ▌
// ▐▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▌

// CO2 Gadget Advanced Firmware
//
// Copyright (C) 2021-2024 Mariete & CO2 Gadget Contributors
// Contact: https://emariete.com
// SPDX-License-Identifier: GPL-3.0-or-later
//
// This file is part of the CO2 Gadget firmware.
//
// This program is free software: you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT
// ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
// FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with
// this program. If not, see <https://www.gnu.org/licenses/>.

// ▐▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▌
// ▐                                _      _                                 ▌
// ▐       ___ _ __ ___   __ _ _ __(_) ___| |_ ___   ___ ___  _ __ ___       ▌
// ▐      / _ \ '_ ` _ \ / _` | '__| |/ _ \ __/ _ \ / __/ _ \| '_ ` _ \      ▌
// ▐     |  __/ | | | | | (_| | |  | |  __/ ||  __/| (_| (_) | | | | | |     ▌
// ▐      \___|_| |_| |_|\__,_|_|  |_|\___|\__\___(_)___\___/|_| |_| |_|     ▌
// ▐▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▌

/*****************************************************************************************************/

#define SUPPORT_CAPTIVE_PORTAL  // Please, don't disable this.

// Functions and enum definitions
void reverseButtons(bool reversed);                 // Defined in CO2_Gadget_Buttons.h
void outputsLoop();                                 // Defined in CO2_Gadget_Outputs.h
void publishMQTTLogData(String logData);            // Defined in CO2_Gadget_MQTT.h
bool putPreferences();                              // Defined in CO2_Gadget_Preferences.h
void menuLoop();                                    // Defined in CO2_Gadget_Menu.h
void setBLEHistoryInterval(uint64_t interval);      // Defined in CO2_Gadget_BLE.h
void refreshBLEOutputs(const char* reason, bool forcePublish = true);  // Defined in CO2_Gadget_BLE.h
void refreshBTHomeBLESettings(const char* reason, bool forcePublish = true);  // Defined in CO2_Gadget_BLE.h
#ifdef SUPPORT_BTHOME_BLE
uint32_t getBTHomeCounterNVSValue();                // Defined in CO2_Gadget_BTHome.h
#endif
String getLowPowerModeName(uint16_t mode);          // Defined in CO2_Gadget_DeepSleep.h
uint64_t getReliableUptimeSeconds();                // Accumulated uptime across deep sleep cycles
String getReliableUptimeFormatted();                // Accumulated uptime formatted as <dd>d <hh>h <mm>m
void restartTimerToDeepSleep();                     // Defined in CO2_Gadget_DeepSleep.h
void toDeepSleep();                                 // Defined in CO2_Gadget_DeepSleep.h
uint16_t getValidatedDeepSleepSeconds();            // Defined in CO2_Gadget_DeepSleep.h
void processPendingCommands();                      // Defined below; called from CO2_Gadget_DeepSleep.h wake path
void startPendingCalibration();                     // Defined below; waits for stable readings
void advanceCalibrationSequence();                  // Defined below; call it on every reading (also on wake)
bool checkSensorDataLost(uint32_t interval);        // Defined below; also called on wake
void stopBLEReadings();                             // Defined in CO2_Gadget_BLE.h
void setDisplayReverse(bool reverse);               // Defined in CO2_Gadget_TFT.h or CO2_Gadget_OLED.h or CO2_Gadget_EINK.h
void setDisplayBrightness(uint16_t newBrightness);  // Defined in CO2_Gadget_TFT.h or CO2_Gadget_OLED.h

// Define enum for toneBuzzerBeep
enum ToneBuzzerBeep {
    BUZZER_TONE_LOW = 300,
    BUZZER_TONE_MED = 1000,
    BUZZER_TONE_HIGH = 2000
};

// Define enum for durationBuzzerBeep
enum DurationBuzzerBeep {
    DURATION_BEEP_SHORT = 50,
    DURATION_BEEP_MEDIUM = 150,
    DURATION_BEEP_LONG = 300
};

// Next data always defined to be able to configure in menu
String hostName = UNITHOSTNAME;
String rootTopic = UNITHOSTNAME;
String discoveryTopic = MQTT_DISCOVERY_PREFIX;
String mqttClientId = UNITHOSTNAME;
String mqttBroker = MQTT_BROKER_SERVER;
String mqttUser = "";
String mqttPass = "";
String wifiSSID = "";
String wifiPass = "";
String MACAddress = "Unset";
uint8_t peerESPNowAddress[] = ESPNOW_PEER_MAC_ADDRESS;

// BLE options
bool enableBLE = true;
bool activeBLE = true;
#ifdef SUPPORT_BTHOME_BLE
bool activeBTHome = false;
bool bthomeEncryption = false;
String bthomeBindKey = "";
// BTHome encryption uses a 32-bit packet counter in the nonce. A long-lived key
// must be replaced before this counter wraps.
uint32_t bthomeCounter = 0;
bool bthomeCounterNeedsSeed = false;
// [BTHOME-SENSEL] Selectable BTHome measurements: bitmask of which values to publish.
enum : uint32_t {
    BTHOME_SEL_BATTERY = 1u << 0,
    BTHOME_SEL_VOLTAGE = 1u << 1,
    BTHOME_SEL_TEMP    = 1u << 2,
    BTHOME_SEL_HUM     = 1u << 3,
    BTHOME_SEL_PRESS   = 1u << 4,
    BTHOME_SEL_CO2     = 1u << 5,
    BTHOME_SEL_PM25    = 1u << 6,
    BTHOME_SEL_PM10    = 1u << 7,
    BTHOME_SEL_PM1     = 1u << 8,  // no standard BTHome object (non-native)
    BTHOME_SEL_PM4     = 1u << 9,  // no standard BTHome object (non-native)
};
// Default selection = the "core" measurements only (CO2, temperature, humidity,
// battery). Optional sensors (pressure, PM2.5/PM10, battery voltage) are opt-in:
// pre-selecting them would show as "selected but not detected" on the many devices
// that lack that hardware. Only applies on first boot; a saved selection wins.
#define BTHOME_DEFAULT_SENSOR_MASK ((uint32_t)(BTHOME_SEL_BATTERY | BTHOME_SEL_TEMP | BTHOME_SEL_HUM | BTHOME_SEL_CO2))
uint32_t bthomeSensors = BTHOME_DEFAULT_SENSOR_MASK;
// Runtime-only mask of measurements populated during this boot/wake. The
// durable bthomeSensors mask remains the user's desired selection.
uint32_t bthomeFreshMeasurements = 0;
#else
constexpr bool activeBTHome = false;
constexpr bool bthomeEncryption = false;
const String bthomeBindKey = "";
constexpr uint32_t bthomeCounter = 0;
#endif
bool isDownloadingBLE = false;

#ifdef SUPPORT_LOW_POWER
constexpr uint32_t BLE_WAKE_SETTINGS_MAGIC = 0xB1E20207;

typedef struct {
    uint32_t magic = 0;
    bool enableBLEOnWake = true;
    bool sensirionBLEOnWake = true;
    bool activeBTHomeOnWake = false;
    bool bthomeEncryptionOnWake = false;
    char bthomeBindKeyOnWake[33] = "";
    uint32_t bthomeSensorsOnWake = 0;
    uint32_t bthomeCounterOnWake = 0;
    uint32_t checksum = 0;
} bleWakeSettings_t;

RTC_DATA_ATTR bleWakeSettings_t bleWakeSettingsRTC;
#endif

// WIFI options
bool activeWIFI = true;
bool troubledWIFI = false;               // There are problems connecting to WIFI. Temporary suspend WIFI
uint64_t timeTroubledWIFI = 0;           // Time since WIFI is troubled
uint64_t timeToRetryTroubledWIFI = 300;  // Time in seconds to retry WIFI connection after it is troubled
uint16_t WiFiConnectionRetries = 0;
uint16_t maxWiFiConnectionRetries = 10;
bool wifiChanged = false;
bool useStaticIP = false;              // Set to true if you want to use a static IP
IPAddress staticIP(192, 168, 1, 199);  // Static IP address
IPAddress gateway(192, 168, 1, 1);     // Network gateway
IPAddress subnet(255, 255, 255, 0);    // Subnet mask
IPAddress dns1(8, 8, 8, 8);            // DNS server
IPAddress dns2(8, 8, 4, 4);            // DNS server

// MQTT options
bool activeMQTT = true;
bool troubledMQTT = false;               // There are problems connecting to MQTT. Temporary suspend MQTT
uint64_t timeTroubledMQTT = 0;           // Time since MQTT is troubled
uint64_t timeToRetryTroubledMQTT = 900;  // Time in seconds to retry MQTT connection after it is troubled (no need to retry so often as it retries automatically everytime WiFi is connected)
bool mqttDiscoverySent = false;
uint16_t timeBetweenMQTTPublish = 60;  // Time in seconds between MQTT transmissions
uint16_t timeToKeepAliveMQTT = 3600;   // Maximum time in seconds between MQTT transmissions - Default: 1 Hour
uint64_t lastTimeMQTTPublished = 0;    // Time of last MQTT transmission
bool mqttShowInConsole = false;

// ESP-NOW options
bool activeESPNOW = false;
bool troubledESPNOW = false;  // There are problems connecting to ESP-NOW. Temporary suspend ESP-NOW
uint8_t channelESPNow = 1;
uint16_t boardIdESPNow = 0;
uint16_t timeBetweenESPNowPublish = 60;  // Time in seconds between ESP-NOW transmissions
uint16_t timeToKeepAliveESPNow = 3600;   // Maximum time in seconds between ESP-NOW transmissions - Default: 1 Hour
uint64_t lastTimeESPNowPublished = 0;    // Time of last ESP-NOW transmission

// OTA options
#ifdef SUPPORT_OTA
bool activeOTA = true;
#else
bool activeOTA = false;
#endif

// Display and menu options
bool mustInitMenu = false;
bool menuInitialized = false;
uint16_t DisplayBrightness = 100;
bool displayReverse = false;
RTC_DATA_ATTR bool showFahrenheit = false;  // In RTC memory: timer wakes do not load the preferences
volatile bool displayShowTemperature = true;
volatile bool displayShowHumidity = true;
volatile bool displayShowBattery = true;
volatile bool displayShowBatteryVoltage = false;
volatile bool displayShowCO2 = true;
volatile bool displayShowPM25 = true;
volatile bool displayShowStatusIcons = true;

// Measurements the display can show. Stored in the preferences: do not change the numbers
enum Measurement : uint8_t {
    MEASUREMENT_AUTO = 0,
    MEASUREMENT_CO2 = 1,
    MEASUREMENT_TEMPERATURE = 2,
    MEASUREMENT_HUMIDITY = 3,
    MEASUREMENT_PM25 = 4,
    MEASUREMENT_NONE = 5,
    // Only for the summary and the screen files: they cannot be chosen in the preferences
    MEASUREMENT_PM1 = 6,
    MEASUREMENT_PM4 = 7,
    MEASUREMENT_PM10 = 8
};
#define DISPLAY_SECONDARY_VALUES 3
// In RTC memory: timer wakes do not load the preferences
RTC_DATA_ATTR uint8_t displayMainValue = MEASUREMENT_AUTO;
RTC_DATA_ATTR uint8_t displaySecondaryValues[DISPLAY_SECONDARY_VALUES] = {MEASUREMENT_AUTO, MEASUREMENT_AUTO, MEASUREMENT_AUTO};  // Left, center, right

// Displays with several screens
#if defined(SUPPORT_TFT) || defined(SUPPORT_EINK) || defined(SUPPORT_OLED)
#define SUPPORT_SCREENS
#endif
#ifdef SUPPORT_EINK
#define SCREEN_DISPLAY "eink"   // Name in the screen files and in the web API
#define SCREEN_ONE_COLOR        // Black and white
#define SCREEN_SECONDS 300      // Usual time in the carousel
#define SCREEN_MIN_SECONDS 180  // The makers of the panels advise not to refresh them more often than this
#elif defined(SUPPORT_OLED)
#define SCREEN_DISPLAY "oled"
#define SCREEN_ONE_COLOR
#define SCREEN_SECONDS 10
#define SCREEN_MIN_SECONDS 1
#else
#define SCREEN_DISPLAY "tft"
#define SCREEN_SECONDS 10
#define SCREEN_MIN_SECONDS 1
#endif

// Built-in screens of the display. Stored in the preferences: do not change the numbers. The installed ones go after them
enum DisplayScreen : uint8_t {
    SCREEN_MAIN = 0,
    SCREEN_CLIMATE = 1,
    SCREEN_PARTICLES = 2,
    SCREEN_SUMMARY = 3,
    SCREEN_CHART = 4,  // Only with SUPPORT_SCREEN_FILES
    SCREEN_NONE = 255
};
enum ScreenCount : uint8_t {
    BUILT_IN_SCREENS = 5,
#if defined(SUPPORT_SCREEN_FILES) && defined(SUPPORT_SCREENS)
    USER_SCREENS = 8,  // Installed from JSON files. Up to 8: one bit each in installedScreens
#else
    USER_SCREENS = 0,
#endif
    DISPLAY_SCREENS = BUILT_IN_SCREENS + USER_SCREENS
};
#define SCREEN_HIDDEN 0xFFFF  // As seconds: neither in the carousel nor with the buttons
struct ScreenUse {
    uint16_t id;
    uint16_t seconds;  // In the carousel (0 = only with the buttons)
};
// All the screens, in the order of the buttons and the carousel. Complete after loading the preferences
RTC_DATA_ATTR ScreenUse screenList[DISPLAY_SCREENS] = {{SCREEN_MAIN, SCREEN_SECONDS}, {SCREEN_CLIMATE, SCREEN_SECONDS}, {SCREEN_PARTICLES, SCREEN_SECONDS}, {SCREEN_SUMMARY, SCREEN_SECONDS}, {SCREEN_CHART, SCREEN_SECONDS}};
volatile uint8_t installedScreens = 0;         // Installed and valid: bit 0 is the first one after the built-in ones
volatile uint8_t installedScreensWithCO2 = 0;  // Those that show the CO2
RTC_DATA_ATTR uint8_t displayNormalScreen = SCREEN_MAIN;             // The one that stays on the display
RTC_DATA_ATTR bool displayCarousel = false;                          // Change the screen from time to time
RTC_DATA_ATTR bool carouselStayOnCO2 = true;                         // Do not leave the CO2 while it is above the red threshold
RTC_DATA_ATTR uint8_t carouselScreen = SCREEN_MAIN;
RTC_DATA_ATTR bool carouselHeld = false;                             // Staying on the CO2
#ifdef SUPPORT_EINK
RTC_DATA_ATTR
#endif
uint32_t carouselMillis = 0;                                         // When the current screen of the carousel started (getCarouselMillis)
uint8_t requestedScreen = SCREEN_NONE;                               // Chosen with the buttons, until displayReturnTime
uint32_t requestedScreenMillis = 0;
uint16_t displayReturnTime = 30;                                     // Seconds to go back to the normal screen (0 = never)
bool debugSensors = false;
bool inMenu = false;
volatile bool shouldWakeUpDisplay = false;
volatile bool shouldRedrawDisplay = false;
volatile bool redrawDisplayOnNextLoop = false;
bool isMenuDirty = false;  // To know if we need to redraw the menu
RTC_DATA_ATTR uint16_t measurementInterval = 10;
uint16_t sampleInterval = 60;
bool bleInitialized = false;
int8_t selectedCO2Sensor = -1;
bool outputsModeRelay = false;

// Variables for buzzer functionality
bool buzzerBeeping = false;
uint16_t toneBuzzerBeep = BUZZER_TONE_MED;
uint16_t durationBuzzerBeep = DURATION_BEEP_MEDIUM;
int16_t timeBetweenBuzzerBeeps = -1;

uint64_t timeInitializationCompleted = 0;

// Variables for Battery reading
float batteryVoltage = 0;
uint8_t batteryLevel = 100;
#ifdef SUPPORT_LOW_POWER
RTC_DATA_ATTR uint16_t vRef = 960;
#else
uint16_t vRef = 960;
#endif
uint16_t batteryDischargedMillivolts = 3200;    // Voltage of battery when we consider it discharged (0%).
uint16_t batteryFullyChargedMillivolts = 4200;  // Voltage of battery when it is considered fully charged (100%).

// Variables to control automatic display off to save power
#ifdef SUPPORT_LOW_POWER
RTC_DATA_ATTR bool hasBattery = false;
RTC_DATA_ATTR bool workingOnExternalPower = true;    // True if working on external power (USB connected)
RTC_DATA_ATTR bool displayOffOnExternalPower = false;
#else
bool hasBattery = false;
bool workingOnExternalPower = true;    // True if working on external power (USB connected)
bool displayOffOnExternalPower = false;
#endif
uint32_t actualDisplayBrightness = 0;  // To know if it's on or off
bool wakeDisplayOnCO2Alert = true;            // Wake display when CO2 rises above the warning threshold (issue #80)
uint16_t timeToDisplayOff = 0;                // Time in seconds to turn off the display to save power.
volatile uint64_t lastTimeButtonPressed = 0;  // Last time stamp button up was pressed
uint32_t displayWokenMillis = 0;              // Last time the display was turned on by a button or an alert

// Variables for color and output ranges
// In RTC memory: timer wakes do not load the preferences
RTC_DATA_ATTR uint16_t co2OrangeRange = 700;
RTC_DATA_ATTR uint16_t co2RedRange = 1000;

// Variables for Improv-Serial
bool waitingForImprov = true;
uint16_t timeToWaitForImprov = 0;  // Time in seconds to wait for improv serial

// Variables for deep sleep
bool interactiveMode = false;
bool deepSleepEnabled = false;
volatile bool pendingDeepSleep = false;  // Set by the web server, whose handlers run in another task
uint64_t startTimerToDeepSleep = 0;
uint64_t lastTimeDeepSleep = 0;

// Define enum for sensors
typedef enum {
    CO2Sensor_NONE = -1,
    CO2Sensor_SCD30 = 1,
    CO2Sensor_SCD40 = 2,
    CO2Sensor_SCD41 = 3,
    CO2Sensor_MHZ19 = 4,
    CO2Sensor_CM1106 = 5,
    CO2Sensor_CM1106SL_NS = 6,
    CO2Sensor_SENSEAIRS8 = 7,
    CO2Sensor_DEMO = 127
} CO2SENSORS_t;

// Calibration phase (stored in RTC, survives deep sleep).
// See: https://github.com/melkati/CO2-Gadget/issues/250
enum CalPhase : uint8_t { CAL_IDLE = 0, CAL_WARMUP = 1 };  // CAL_WARMUP: requested, waiting for stable readings

#include "CO2_Gadget_Calibration.h"
RTC_DATA_ATTR CalHistory calHistory;
// Set it (from any task) when the previous readings are no longer valid to calibrate: sensor
// started or calibrated, or a setting that changes the readings.
RTC_DATA_ATTR volatile bool calHistoryResetPending = false;

// Per-sensor readings that must be stable before a field calibration may be applied.
struct CalWarmup {
    uint16_t minReadings;
    uint16_t minSeconds;
    uint16_t maxSeconds;  // Give up if the readings are not stable after this time
};
CalWarmup getCalWarmup();  // Defined after the sensor includes; used by the web status endpoints too

// Reference values accepted for each sensor.
struct CalRange {
    uint16_t minPpm;
    uint16_t maxPpm;
    uint16_t fixedPpm;  // The sensor always calibrates to this value, whatever is requested. 0: to the requested one
};
CalRange getCalRange();
uint16_t getCalTargetPpm(int ppm);  // Value the sensor will really use, or 0 if it cannot be calibrated to that one

// Outcome of the last calibration since power on, for the web page and the display.
enum CalResult : uint8_t { CAL_RESULT_NONE = 0,
                           CAL_RESULT_OK = 1,
                           CAL_RESULT_FAILED = 2,       // Rejected by the sensor, or no reply
                           CAL_RESULT_UNSTABLE = 3,     // Not applied: the readings did not become stable
                           CAL_RESULT_NO_READINGS = 4,  // Not applied: not enough readings
                           CAL_RESULT_UNVERIFIED = 5,   // Sent, but the sensor does not confirm it
                           CAL_RESULT_BAD_VALUE = 6 };  // Not applied: the sensor cannot be calibrated to that value
RTC_DATA_ATTR uint8_t calResult = CAL_RESULT_NONE;
RTC_DATA_ATTR bool calResultMQTTPending = false;  // Outcome not sent by MQTT yet. In low power it can wait several wakes
uint32_t calResultMillis = 0;
#define CAL_RESULT_SCREEN_MS 10000  // Time the display shows the outcome

// Texts for the REST API and MQTT
const char *getCalResultText() {
    switch (calResult) {
        case CAL_RESULT_NONE:       return "";
        case CAL_RESULT_OK:         return "ok";
        case CAL_RESULT_UNVERIFIED: return "unverified";
        default:                    return "failed";
    }
}

const char *getCalFailReasonText() {
    switch (calResult) {
        case CAL_RESULT_FAILED:      return "rejected";
        case CAL_RESULT_UNSTABLE:    return "unstable";
        case CAL_RESULT_NO_READINGS: return "noReadings";
        case CAL_RESULT_BAD_VALUE:   return "invalidValue";
        default:                     return "";
    }
}

// LOW POWER MODES
// typedef enum LowPowerMode { HIGH_PERFORMANCE, BASIC_LOWPOWER, MEDIUM_LOWPOWER, MAXIMUM_LOWPOWER };

typedef struct {
    uint16_t lowPowerMode;  // 0 = HIGH_PERFORMANCE (no deep sleep), 1 = LOW_POWER (deep sleep enabled)
    CO2SENSORS_t co2Sensor;
    uint16_t waitToGoDeepSleepOn1stBoot;  // Give an opportunity to user to interact with the device before going to deep sleep
    uint16_t timeSleeping;
    uint32_t gpioConfig;
    bool waitingForDataReady;
    uint16_t activateWiFiEvery;         // Connect to WiFi every X deep sleep cycles (0 to disable)
    uint16_t redrawDisplayEveryCycles;  // Redraw display every X deep sleep cycles (0 to disable)
    uint16_t cyclesLeftToWiFiConnect;
    uint16_t cyclesLeftToRedrawDisplay;
    uint16_t lastCO2Value;
    float lastTemperatureValue;
    float lastHumidityValue;
    bool activeBLEOnWake = true;
    bool hasPressureOnWake;  // A pressure sensor (BME280) was present at sleep; gates the SUPPORT_LOW_POWER_PRESSURE wake read
    bool activeWifiOnWake;
    bool sendMQTTOnWake;
    bool sendESPNowOnWake;
    bool displayOnWake;
    bool displayReverseOnWake;  // Display reverse on wake. Here to avoid having to read preferences on wake
    uint16_t timeToDisplayOnWake = 3;
    bool measurementsStarted;
    uint64_t bootTimes;
    uint64_t uptimeMillis;
    bool lastWifiRSSIValid;
    int16_t lastWifiRSSI;
    // Requested calibration + pending ambient pressure, carried across deep sleep: the
    // calibration can wait for stable readings during several low-power wake cycles.
    // See: https://github.com/melkati/CO2-Gadget/issues/250
    uint8_t calPhase;            // CalPhase: CAL_IDLE / CAL_WARMUP (set by beginCalibrationSequence)
    uint16_t calTargetPpm;       // reference ppm to calibrate to
    uint32_t calStartUptimeSec;  // reliable uptime when the calibration was requested
    bool calForceContinuous;     // pause deep sleep for sensors needing continuous operation (CM1106)
    bool setAmbientPressureOnNextWake;
    uint16_t pendingAmbientPressureValue;
} deepSleepData_t;

RTC_DATA_ATTR deepSleepData_t deepSleepData;

uint64_t getReliableUptimeSeconds() {
    return (deepSleepData.uptimeMillis + millis()) / 1000;
}

// Longest loop() iteration in ms. Two independent readers, so one does not reset the other: the web UI
// gets the maximum of the last 10-20 s and MQTT the maximum since its last publish.
#define LOOP_METRICS_WINDOW_MS 10000
uint32_t loopMaxMsWindow[2] = {0, 0};  // current and previous window
uint32_t loopMaxMsMQTT = 0;

void updateLoopMetrics() {  // called once per loop(): measures from one call to the next
    static uint32_t lastCall = millis();
    static uint32_t windowStart = lastCall;
    uint32_t now = millis();
    uint32_t elapsed = now - lastCall;
    lastCall = now;
    if (now - windowStart >= LOOP_METRICS_WINDOW_MS) {
        windowStart = now;
        loopMaxMsWindow[1] = loopMaxMsWindow[0];
        loopMaxMsWindow[0] = 0;
    }
    if (elapsed > loopMaxMsWindow[0]) loopMaxMsWindow[0] = elapsed;
    if (elapsed > loopMaxMsMQTT) loopMaxMsMQTT = elapsed;
}

uint32_t getLoopMaxMs() {
    return max(loopMaxMsWindow[0], loopMaxMsWindow[1]);
}

String getReliableUptimeFormatted() {
    uint64_t totalMinutes = (deepSleepData.uptimeMillis + millis()) / 60000;
    uint64_t days = totalMinutes / 1440;
    uint8_t hours = (totalMinutes % 1440) / 60;
    uint8_t minutes = totalMinutes % 60;
    char uptime[32];

    snprintf(uptime, sizeof(uptime), "%02llu%c %02u%c %02u%c",
             static_cast<unsigned long long>(days),
             'd',
             static_cast<unsigned int>(hours),
             'h',
             static_cast<unsigned int>(minutes),
             'm');
    return String(uptime);
}

#ifdef BUILD_GIT
#undef BUILD_GIT
#endif  // ifdef BUILD_GIT
#define BUILD_GIT __DATE__
// Variables for Captive Portal
#ifdef SUPPORT_CAPTIVE_PORTAL
bool captivePortalActive = false;
bool forceCaptivePortalActive = false;
bool captivePortalNoTimeout = false;
bool relaxedSecurity = false;
bool captivePortalDebug = false;
uint16_t timeToWaitForCaptivePortal = 60;  // Time in seconds to wait for captive portal
uint64_t timeCaptivePortalStarted = 0;
#endif

#ifdef CUSTOM_I2C_SDA
#undef I2C_SDA
#define I2C_SDA CUSTOM_I2C_SDA
#endif
#ifdef CUSTOM_I2C_SCL
#undef I2C_SCL
#define I2C_SCL CUSTOM_I2C_SCL
#endif

#include <WiFi.h>
#include <Wire.h>

#include "driver/adc.h"
#include "soc/rtc_cntl_reg.h"  // disable brownout problems
#include "soc/soc.h"           // disable brownout problems

#ifdef SUPPORT_MDNS
#include <ESPmDNS.h>
#endif
// #include <WiFiUdp.h>
#include <AsyncTCP.h>
#ifdef SUPPORT_CAPTIVE_PORTAL
#include <DNSServer.h>
#endif
#include <ESPAsyncWebServer.h>

#include "AsyncJson.h"
#ifdef SUPPORT_OTA
#include <ElegantOTA.h>
#endif
#include <FS.h>
#include <SPIFFS.h>

#ifdef TIMEDEBUG
#include "Timer.h"
Timer timer;
Timer timerAwake;
Timer timerLightSleep;
#endif

enum notificationTypes { notifyNothing,
                         notifyInfo,
                         notifyWarning,
                         notifyError };
bool displayNotification(String notificationText, notificationTypes notificationType);
bool displayNotification(String notificationText, String notificationText2, notificationTypes notificationType);
#if (!SUPPORT_OLED && !SUPPORT_TFT && !SUPPORT_EINK)
bool displayNotification(String notificationText, String notificationText2, notificationTypes notificationType) { return true; }
bool displayNotification(String notificationText, notificationTypes notificationType) { return true; }
#endif

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                                   SETUP SENSORS                                   *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include <CO2_Gadget_Sensors.h>

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                           INCLUDE BATTERY FUNCTIONALITY                           *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include "CO2_Gadget_Battery.h"

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********         UNIFIED OUTPUTS: GPIO relays, RGB LEDs, NeoPixel, Buzzer                  *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include "CO2_Gadget_Outputs.h"

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********        FUNCTIONALITY TO STORE PREFERENCES IN NON VOLATILE MEMORY                  *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include "CO2_Gadget_Preferences.h"

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                          SETUP CIRCULAR BUFFER FUNCTIONALITY                      *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#ifdef SUPPORT_CIRCULAR_BUFFER
#include "CO2_Gadget_CircularBufferManager.h"
#endif
#include "CO2_Gadget_History.h"

bool isLowPowerModeSelected() {
    return deepSleepData.lowPowerMode != HIGH_PERFORMANCE;
}

// The sensor measures continuously. If not, there is one reading per deep sleep wake.
bool isCalContinuous() {
    return (deepSleepData.lowPowerMode == HIGH_PERFORMANCE) || deepSleepData.calForceContinuous;
}

// Seconds between the readings used to calibrate.
uint32_t getCalReadingInterval() {
    return isCalContinuous() ? measurementInterval : deepSleepData.timeSleeping;
}

// Longest time without readings that keeps the previous ones valid to calibrate.
uint32_t getCalMaxGapSeconds() {
    return 3 * max(getCalReadingInterval(), (uint32_t)30);
}

// Stability of the last readings.
CalAir getCalAir() {
    if (calHistoryResetPending || ((uint32_t)getReliableUptimeSeconds() - calHistory.lastSec > getCalMaxGapSeconds())) {
        return {CAL_AIR_COLLECTING, 0, 0, 0, 0};
    }
    return calHistoryEvaluate(calHistory, getCalWarmup().minReadings);
}

// Approximate time to collect the readings needed, starting from none.
uint32_t getCalibrationDurationSeconds() {
    CalWarmup w = getCalWarmup();
    return max((uint32_t)w.minSeconds, (w.minReadings + 1) * getCalReadingInterval());
}

// Minimum time until the requested calibration is applied: it takes longer if the air is not stable.
uint32_t getCalibrationRemainingSeconds() {
    if (deepSleepData.calPhase == CAL_IDLE) return 0;
    CalWarmup w = getCalWarmup();
    CalAir air = getCalAir();
    if (air.state != CAL_AIR_COLLECTING) return 0;
    if (!air.readings) return getCalibrationDurationSeconds();
    uint32_t timeLeft = (air.spanSec < w.minSeconds) ? w.minSeconds - air.spanSec : 0;
    uint32_t readingsLeft = (air.readings < w.minReadings) ? w.minReadings - air.readings : 0;
    return max(timeLeft, readingsLeft * getCalReadingInterval());
}

// Time after the request to give up if the readings are not stable.
uint32_t getCalibrationMaxWaitSeconds() {
    CalWarmup w = getCalWarmup();
    return max((uint32_t)w.maxSeconds, 3 * (w.minReadings + 1) * getCalReadingInterval());
}

String formatMinutesSeconds(uint32_t seconds) {
    return String(seconds / 60) + (seconds % 60 < 10 ? ":0" : ":") + String(seconds % 60);
}

// From boot, or from the selection of another sensor, until its first reading. The time that it takes depends
// on the sensor and the interval, so show the time elapsed. A button wake from deep sleep does not start the
// sensors: it shows the reading kept in RTC memory, if there is one.
bool getFirstReadingNotice(String &line1, String &line2, String &line3, bool countdown) {
    if (firstSensorReadingReceived || ((co2 != 0) && (esp_reset_reason() == ESP_RST_DEEPSLEEP))) return false;
    line1 = "Waiting for the";
    line2 = "first reading";
    line3 = countdown ? formatMinutesSeconds((millis() - sensorBootstrapStartMs) / 1000) : String();
    return true;
}

// Lines for the display without sensor data, while a calibration waits and shortly after it, and until the
// first reading.
// Returns false if there is nothing to show.
// Calibration, only while awake: in low power the sleeping screen must keep showing the readings.
// countdown: show the time, every second. False for displays too slow for it (e-ink).
bool getCalibrationNotice(String &line1, String &line2, String &line3, bool countdown) {
    if (sensorDataLost) {
        line1 = "No sensor data";
        line2 = "Check sensor";
        line3 = "";
        return true;
    }
    if (!isCalContinuous()) return getFirstReadingNotice(line1, line2, line3, countdown);
    if (deepSleepData.calPhase != CAL_IDLE) {
        uint32_t left = getCalibrationRemainingSeconds();
        line1 = "Calibrating " + String(deepSleepData.calTargetPpm) + " ppm";
        if (getCalAir().state == CAL_AIR_UNSTABLE) {
            line2 = "Air not stable";
        } else if (countdown) {
            line2 = formatMinutesSeconds(left) + " or more";
        } else {
            line2 = "Wait " + String((left + 59) / 60) + " min or more";
        }
        line3 = "Keep in fresh air";
        return true;
    }
    if ((calResult == CAL_RESULT_NONE) || (calResultMillis == 0) || (millis() - calResultMillis > CAL_RESULT_SCREEN_MS)) {
        return getFirstReadingNotice(line1, line2, line3, countdown);
    }
    line1 = (calResult == CAL_RESULT_OK) ? "Calibration done" : (calResult == CAL_RESULT_FAILED) ? "Calibration failed" : (calResult == CAL_RESULT_UNVERIFIED) ? "Calibration sent" : "Not calibrated";
    line2 = (calResult == CAL_RESULT_UNSTABLE) ? "Air not stable" : (calResult == CAL_RESULT_NO_READINGS) ? "No readings" : String(deepSleepData.calTargetPpm) + " ppm";
    line3 = "";
    if (calResult == CAL_RESULT_UNVERIFIED) line3 = "Check readings";
    if (calResult == CAL_RESULT_BAD_VALUE) line3 = "Use " + String(getCalRange().minPpm) + "-" + String(getCalRange().maxPpm);
    return true;
}

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                           INCLUDE WIFI FUNCTIONALITY                              *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include <CO2_Gadget_WIFI.h>

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                         INCLUDE IMPROV FUNCTIONALITY                              *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include "CO2_Gadget_Improv.h"

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                         INCLUDE ESP-NOW FUNCTIONALITY                             *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include <CO2_Gadget_ESP-NOW.h>

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                            SETUP MQTT FUNCTIONALITY                               *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include "CO2_Gadget_MQTT.h"

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                              SETUP BLE FUNCTIONALITY                              *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include "CO2_Gadget_BLE.h"

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                             SETUP OTA FUNCTIONALITY                               *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#ifdef SUPPORT_OTA
#include <ElegantOTA.h>
#endif

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********               INCLUDE EINK DISPLAY FUNCTIONALITY (UNFINISHED WIP)                 *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#if defined SUPPORT_EINK
#include "CO2_Gadget_Measurements.h"
#include <CO2_Gadget_EINK.h>
#include "CO2_Gadget_ScreenUpload.h"
#endif

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********               INCLUDE OLED DISPLAY FUNCTIONALITY (UNFINISHED WIP)                 *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#if defined SUPPORT_OLED
#include "CO2_Gadget_Measurements.h"
#include <CO2_Gadget_OLED.h>
#include "CO2_Gadget_ScreenUpload.h"
#endif

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                      INCLUDE TFT DISPLAY FUNCTIONALITY                            *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#if defined SUPPORT_TFT
#include "CO2_Gadget_Measurements.h"
#include "CO2_Gadget_TFT.h"
#include "CO2_Gadget_ScreenUpload.h"
#endif

// CO2_Gadget_Buzzer.h and CO2_Gadget_Neopixel.h are included via CO2_Gadget_Outputs.h above

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                         INCLUDE MENU FUNCIONALITY                                 *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include "CO2_Gadget_Menu.h"

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                      SETUP PUSH BUTTONS FUNCTIONALITY                             *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include "Arduino.h"
#include "CO2_Gadget_Buttons.h"

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                       INCLUDE LOW POWER FUNCIONALITY                              *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
#include <CO2_Gadget_DeepSleep.h>

/*****************************************************************************************************/

static int64_t lastReadingsCommunicationTime = 0;
static int startCheckingAfterUs = 1900000;

void wakeUpDisplay() {
    if (actualDisplayBrightness == 0) {
#if defined(SUPPORT_OLED) || defined(SUPPORT_TFT)
        setDisplayBrightness(DisplayBrightness);
        // publishMQTTLogData("Display woken up. Setting display brightness to " + String(DisplayBrightness));
        // Serial.println("-->[MAIN] Display woken up. Setting display brightness to " + String(DisplayBrightness));
#endif
        lastTimeButtonPressed = displayWokenMillis = millis();
    }
    return;
}

// ---- Calibration once the readings are stable ------------------------------
// Field calibration on these sensors is only valid after the sensor has been
// measuring in a stable, homogeneous CO2 environment for a sensor-specific time.
// The time before the request counts too: calHistory keeps the last readings. In
// low-power mode there is one reading per wake, so the history is in RTC memory.
// See: https://github.com/melkati/CO2-Gadget/issues/250, issues/41 and issues/289
CalWarmup getCalWarmup() {
    switch (deepSleepData.co2Sensor) {
        case CO2Sensor_SCD40:
        case CO2Sensor_SCD41:        return {5, 180, 900};    // >3 min / 5 single shots (SCD4x Low Power Operation)
        case CO2Sensor_SCD30: {
            if (isCalContinuous()) return {4, 120, 900};      // 2 min (SCD30 Field Calibration)
            // 6 min or 5 measurement intervals (SCD30 Low Power Mode application note)
            const uint16_t seconds = min((uint32_t)21600, max((uint32_t)360, 5 * getCalReadingInterval()));
            return {4, seconds, (uint16_t)(3 * seconds)};
        }
        case CO2Sensor_MHZ19:        return {3, 1200, 2400};  // ~20 min at 400 ppm before zero-point calibration
        case CO2Sensor_CM1106:
        case CO2Sensor_CM1106SL_NS: {                         // 2 min, and 3 measurements: the SL-NS can take 2 min for each
            const uint16_t seconds = min((uint32_t)21600, max((uint32_t)120, 3 * (uint32_t)cm1106PeriodSeconds));
            return {3, seconds, (uint16_t)max((uint32_t)900, 3 * (uint32_t)seconds)};
        }
        case CO2Sensor_SENSEAIRS8:   return {3, 120, 900};    // fresh-air exposure, then background manual_calibration()
        default:                     return {1, 0, 900};      // DEMO / NONE: immediate (for testing)
    }
}

// Fresh air is ~400-430 ppm, so a value below 400 (or 0) is not a valid reference.
CalRange getCalRange() {
    switch (deepSleepData.co2Sensor) {
        // Their command has no value: it always means 400 ppm. Only values of fresh air are
        // accepted, because calibrating to 400 in, for example, gas of 800 ppm spoils the readings.
        case CO2Sensor_MHZ19:
        case CO2Sensor_SENSEAIRS8:  return {400, 450, 400};
        case CO2Sensor_CM1106:
        case CO2Sensor_CM1106SL_NS: return {400, 1500, 0};
        default:                    return {400, 2000, 0};
    }
}

uint16_t getCalTargetPpm(int ppm) {
    const CalRange range = getCalRange();
    if ((ppm < range.minPpm) || (ppm > range.maxPpm)) return 0;
    return range.fixedPpm ? range.fixedPpm : ppm;
}

void finishCalibration(CalResult result) {
    deepSleepData.calPhase = CAL_IDLE;
    deepSleepData.calForceContinuous = false;  // resume deep sleep if it was paused for this calibration
    calResult = result;
    calResultMillis = millis();
    calResultMQTTPending = true;
}

void beginCalibrationSequence(uint16_t requestedPpm) {
    const uint16_t ppm = getCalTargetPpm(requestedPpm);
    if (!ppm) {
        Serial.println("-->[CAL][ERROR] Not calibrated: this sensor cannot be calibrated to " + String(requestedPpm) + " ppm (valid " +
                       String(getCalRange().minPpm) + "-" + String(getCalRange().maxPpm) + ")");
        deepSleepData.calTargetPpm = requestedPpm;
        loadCalibrationValue();  // It keeps the last one applied
        finishCalibration(CAL_RESULT_BAD_VALUE);
        return;
    }
    if (ppm != requestedPpm) Serial.println("-->[CAL] This sensor always calibrates to " + String(ppm) + " ppm");
    calibrationValue = ppm;
    // CM1106 re-inits its driver and toggles CM1106_ENABLE_PIN on each deep-sleep
    // wake, so it is not guaranteed to stay continuously powered/measuring while a
    // warm-up spans sleeps — and its field calibration needs continuous operation.
    // Instead of refusing, pause deep sleep for the duration of the calibration so
    // the sensor runs continuously, then resume deep sleep when it completes (flag
    // cleared in advanceCalibrationSequence()). SCD30/SCD4x stay powered across
    // sleep (and SCD4x's one-shot-per-wake warm-up matches the datasheet), so they
    // keep calibrating across wakes. See: https://github.com/melkati/CO2-Gadget/issues/250
    bool isCm1106 = (deepSleepData.co2Sensor == CO2Sensor_CM1106) ||
                    (deepSleepData.co2Sensor == CO2Sensor_CM1106SL_NS);
    deepSleepData.calForceContinuous = (isCm1106 && (deepSleepData.lowPowerMode != HIGH_PERFORMANCE));
    if (deepSleepData.calForceContinuous) {
        Serial.println("-->[CAL] CM1106 needs continuous operation: pausing deep sleep until calibration completes.");
        // Ensure the sensor is in continuous measurement mode so sensors.loop() yields readings.
        if (sensors.isSensorRegistered(SENSORS::SCM1106)) {
            sensors.cm1106->set_working_status(CM1106_CONTINUOUS_MEASUREMENT);
        }
    }
    calResult = CAL_RESULT_NONE;
    calResultMQTTPending = false;
    deepSleepData.calPhase = CAL_WARMUP;
    deepSleepData.calTargetPpm = ppm;
    deepSleepData.calStartUptimeSec = (uint32_t)getReliableUptimeSeconds();
    CalWarmup w = getCalWarmup();
    Serial.println("-->[CAL] Calibration to " + String(ppm) + " ppm requested. Needs " + String(w.minReadings) +
                   " readings over >=" + String(w.minSeconds) + " s in stable air, before or after the request.");
}

// Start the calibration requested from the menu, web, MQTT, BLE or ESP-NOW. If another one is
// still waiting for stable readings, the new request replaces it.
void startPendingCalibration() {
    pendingCalibration = false;  // Before reading the value: a request sets the value first
    if ((deepSleepData.calPhase != CAL_IDLE) && !getCalTargetPpm(calibrationValue)) {
        Serial.println("-->[CAL] Ignoring request for " + String(calibrationValue) + " ppm, not valid. Still waiting to calibrate to " + String(deepSleepData.calTargetPpm) + " ppm");
        calibrationValue = deepSleepData.calTargetPpm;
        return;
    }
    beginCalibrationSequence(calibrationValue);  // Checks the value
}

// Forced recalibration of an SCD40/SCD41, in any power mode. The one in the sensors library
// does nothing if the sensor is not registered (low power wakes) and does not report failures.
bool recalibrateSCD4x(uint16_t ppm) {
    beginSCD4xOnce();
    sensors.scd4x.stopPeriodicMeasurement();  // The sensor must be idle; the driver waits the 500 ms required
    deepSleepData.measurementsStarted = false;
    uint16_t frcCorrection = 0xFFFF;
    uint16_t error = sensors.scd4x.performForcedRecalibration(ppm, frcCorrection);
    // In low power leave it idle: toDeepSleep() starts the measurement that each model needs
    if (deepSleepData.lowPowerMode == HIGH_PERFORMANCE) sensors.scd4x.startPeriodicMeasurement();
    if (error || (frcCorrection == 0xFFFF)) {  // 0xFFFF: rejected by the sensor
        Serial.println("-->[CAL][ERROR] SCD4x forced recalibration failed. Error: " + String(error) + ", correction: 0x" + String(frcCorrection, HEX));
        return false;
    }
    Serial.println("-->[CAL] SCD4x forced recalibration done. Correction: " + String((int)frcCorrection - 0x8000) + " ppm");
    return true;
}

// Forced recalibration of an SCD30, in any power mode. In low power the sensors library is not
// initialized, and doing it would reset the sensor and upset the readings just before calibrating.
bool recalibrateSCD30(uint16_t ppm) {
    if (sensors.isSensorRegistered(SENSORS::SSCD30)) return sensors.scd30.forceRecalibrationWithReference(ppm);
    SCD30NoReset scd30;
    reInitI2C();
    return scd30.attach(&Wire) && scd30.forceRecalibrationWithReference(ppm);
}

// Calibration of the UART sensors, checking the reply of each one. They are used through their
// drivers because setCO2RecalibrationFactor() of the sensors library does not return the outcome.
CalResult recalibrateUartSensor(uint16_t ppm) {
    if (sensors.isSensorRegistered(SENSORS::SCM1106)) {
        return sensors.cm1106->start_calibration(ppm) ? CAL_RESULT_OK : CAL_RESULT_FAILED;
    }
    if (sensors.isSensorRegistered(SENSORS::SAIRS8)) {
        if (!sensors.s8->manual_calibration()) return CAL_RESULT_FAILED;
        // The command was accepted. The sensor sets a flag when it is done, after its next measurement (every 4 s)
        const uint32_t start = millis();
        while (millis() - start < 10000) {
            delay(1000);
            if (sensors.s8->get_acknowledgement() & S8_MASK_CO2_BACKGROUND_CALIBRATION) return CAL_RESULT_OK;
        }
        return CAL_RESULT_UNVERIFIED;
    }
    if (sensors.isSensorRegistered(SENSORS::SMHZ19)) {
        sensors.mhz19.calibrate();  // The sensor does not reply to this command
        for (uint8_t i = 0; i < 3; i++) {
            sensors.mhz19.getCO2();
            if (sensors.mhz19.errorCode == RESULT_OK) return CAL_RESULT_UNVERIFIED;  // At least it is connected
        }
    }
    return CAL_RESULT_FAILED;
}

// Apply the requested calibration if the last readings are stable, or give up if it takes too long.
void applyCalibrationIfStable() {
    if (deepSleepData.calPhase != CAL_WARMUP) return;
    const CalAir air = getCalAir();
    if (air.state != CAL_AIR_STABLE) {
        if ((uint32_t)getReliableUptimeSeconds() - deepSleepData.calStartUptimeSec < getCalibrationMaxWaitSeconds()) return;
        Serial.println("-->[CAL][ERROR] Not calibrated: the readings are not stable. Spread " + String(air.spreadPpm) +
                       " ppm, drift " + String(air.driftPpm) + " ppm, " + String(air.readings) + " readings");
        finishCalibration(air.state == CAL_AIR_UNSTABLE ? CAL_RESULT_UNSTABLE : CAL_RESULT_NO_READINGS);
        return;
    }

    const uint16_t ppm = deepSleepData.calTargetPpm;
    Serial.println("-->[CAL] Stable readings (spread " + String(air.spreadPpm) + " ppm, drift " + String(air.driftPpm) +
                   " ppm in " + String(air.spanSec) + " s). Calibrating sensor to " + String(ppm) + " ppm.");
    calHistoryResetPending = true;  // The next readings are not comparable with the previous ones
    CalResult result = CAL_RESULT_OK;
    if ((deepSleepData.co2Sensor == CO2Sensor_SCD40) || (deepSleepData.co2Sensor == CO2Sensor_SCD41)) {
        if (!recalibrateSCD4x(ppm)) result = CAL_RESULT_FAILED;
    } else if (deepSleepData.co2Sensor == CO2Sensor_SCD30) {
        if (!recalibrateSCD30(ppm)) result = CAL_RESULT_FAILED;
    } else {
        result = recalibrateUartSensor(ppm);
    }
    finishCalibration(result);
    if (result == CAL_RESULT_FAILED) {
        Serial.println("-->[CAL][ERROR] The sensor did not accept the calibration, or did not reply.");
        return;
    }
    if (!pendingCalibration) calibrationValue = ppm;  // Keep the value of a request that has just arrived
    saveCalibrationValue(ppm);  // persist so the value survives reboot. See issue #250
    Serial.println((result == CAL_RESULT_OK) ? "-->[CAL] Calibration done and value persisted." : "-->[CAL] Calibration sent, but the sensor does not confirm it. Check the readings.");
}

// Add a fresh sensor reading to the history and advance the requested calibration, if any.
// Called once per reading: from readingsLoop() in high-performance mode and from the
// deep-sleep wake handler in low-power mode (one reading per wake).
void advanceCalibrationSequence() {
    if (calHistoryResetPending) {
        calHistoryResetPending = false;
        memset(&calHistory, 0, sizeof(calHistory));
    }
    calHistoryAdd(calHistory, (uint32_t)getReliableUptimeSeconds(), co2, isCalContinuous(), getCalWarmup().minSeconds, getCalMaxGapSeconds());
    if (deepSleepData.calPhase != CAL_WARMUP) return;
    const CalAir air = getCalAir();
    Serial.println("-->[CAL] Waiting for stable air: " + String(air.readings) + " readings in " + String(air.spanSec) +
                   " s, spread " + String(air.spreadPpm) + " ppm, drift " + String(air.driftPpm) + " ppm (CO2 " + String(co2) + " ppm)");
    applyCalibrationIfStable();
}

void processPendingCommands() {
    if (isDownloadingBLE) return;
    if (pendingCalibration == true) {
        // Calibrated below if the last readings are stable; if not, it waits for them
        // (across wakes in low power).
        startPendingCalibration();
    }

    // In low power mode only right after a reading, from advanceCalibrationSequence()
    if (isCalContinuous()) applyCalibrationIfStable();

    if (pendingAmbientPressure == true) {
        pendingAmbientPressure = false;
        if (ambientPressureValue != 0) {
            // Ambient pressure (mbar == hPa) enables continuous pressure compensation
            // and overrides altitude-based compensation. Only the Sensirion CO2 sensors
            // support it. See: https://github.com/melkati/CO2-Gadget/issues/250
            Serial.println("-->[MAIN] Setting ambient pressure for CO2 sensor to " + String(ambientPressureValue) + " mbar");
            // CO2 changes about 0.1 % per mbar: the small updates sent by MQTT do not matter
            RTC_DATA_ATTR static uint16_t calHistoryPressure = 0;
            if (abs((int)ambientPressureValue - (int)calHistoryPressure) > 5) {
                calHistoryPressure = ambientPressureValue;
                calHistoryResetPending = true;
            }
            bool isScd4x = (deepSleepData.co2Sensor == CO2Sensor_SCD40) ||
                           (deepSleepData.co2Sensor == CO2Sensor_SCD41);
            bool isScd30 = (deepSleepData.co2Sensor == CO2Sensor_SCD30);
            if (isScd4x) {
                beginSCD4xOnce();
                // SCD4x takes hPa (== mbar) and accepts it during periodic measurement.
                uint16_t err = sensors.scd4x.setAmbientPressure(ambientPressureValue);
                if (err) Serial.println("-->[MAIN][ERROR] SCD4x setAmbientPressure error: " + String(err));
            } else if (isScd30 && sensors.isSensorRegistered(SENSORS::SSCD30)) {
                // SCD30 sets pressure by (re)starting continuous measurement; valid 700-1400 mbar.
                if ((ambientPressureValue >= 700) && (ambientPressureValue <= 1400)) {
                    sensors.scd30.startContinuousMeasurement(ambientPressureValue);
                } else {
                    Serial.println("-->[MAIN] SCD30 ambient pressure out of range (700-1400 mbar); ignoring " + String(ambientPressureValue));
                }
            } else {
                Serial.println("-->[MAIN] Ambient pressure compensation not supported for the active sensor; ignoring.");
            }
        } else {
            Serial.println("-->[MAIN] Avoiding setting ambient pressure with invalid value (0 mbar)");
        }
    }
}

void initThresholds() {
    thresholdsManager.loadThresholdsFromNVR();
#ifdef DEBUG_THRESHOLDS
    Serial.print("-->[THRE] Thresholds loaded from NVRAM\t: ");
    printThresholdsFromNVR();
#endif
}

void readingsLoop() {
    if (isDownloadingBLE) return;
    if (esp_timer_get_time() - lastReadingsCommunicationTime >= startCheckingAfterUs) {
        if (newReadingsAvailable) {
            lastReadingsCommunicationTime = esp_timer_get_time();
            newReadingsAvailable = false;
            // Update the calibration history on each fresh reading. Fires in
            // high-performance mode and while a calibration has paused deep sleep
            // (CM1106 forced-continuous); in normal low power the deep-sleep wake
            // handler advances it once per wake instead. See issue #250.
            if (isCalContinuous()) advanceCalibrationSequence();
            nav.idleChanged = true;  // Must redraw display as there are new readings
#ifdef SUPPORT_CIRCULAR_BUFFER
            addCO2Value(co2);
#endif
#ifdef SUPPORT_BLE
            publishBLE(sensorDataRecovered, sensorDataRecovered);
#endif
            sensorDataRecovered = false;
#ifdef SUPPORT_MQTT
            publishMQTT();
#endif
#ifdef SUPPORT_ESPNOW
            publishESPNow();
#endif

            // Issue #80: Wake display when CO2 rises above the warning threshold
#if defined(SUPPORT_OLED) || defined(SUPPORT_TFT)
            if (wakeDisplayOnCO2Alert && actualDisplayBrightness == 0) {
                static bool co2WasBelowAlertThreshold = true;
                if (co2 >= co2OrangeRange && co2WasBelowAlertThreshold) {
                    shouldWakeUpDisplay = true;
                    co2WasBelowAlertThreshold = false;
                } else if (co2 < (co2OrangeRange - PIN_HYSTERESIS)) {
                    co2WasBelowAlertThreshold = true;
                }
            }
#endif
        }
    }
}

// Discard the last reading if there has not been a new one for too long: 3 readings, 90 s at least.
// Returns true only when it happens.
bool checkSensorDataLost(uint32_t readingInterval) {
    const uint32_t silence = (uint32_t)getReliableUptimeSeconds() - lastSensorReadingSec;
    if (sensorDataLost || (silence <= 3 * max(readingInterval, (uint32_t)30))) return false;
    Serial.println("-->[SENS][ERROR] No new readings from the sensor for " + String(silence) + " s. Check the sensor and its wiring.");
    sensorDataLost = true;
    newReadingsAvailable = false;
    co2 = 0;  // The same as before the first reading
    temp = hum = 0;
    deepSleepData.lastCO2Value = 0;
    deepSleepData.lastTemperatureValue = deepSleepData.lastHumidityValue = 0;
    calHistoryResetPending = true;
    lastTimeMQTTPublished = 0;  // Tell it now
#ifdef SUPPORT_BTHOME_BLE
    bthomeFreshMeasurements = 0;
#endif
    return true;
}

void sensorDataLoop() {
    // The sensors are not read during a BLE download, nor after a button wake from deep sleep
    if (isDownloadingBLE || ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (sensors.getSensorsRegisteredCount() == 0))) {
        lastSensorReadingSec = (uint32_t)getReliableUptimeSeconds();
        return;
    }
    restartSilentSCD4x();
    if (checkSensorDataLost(measurementInterval)) {
        outputsOff();
        stopBLEReadings();
    }
    if (!sensorDataLost) return;
#ifdef SUPPORT_CIRCULAR_BUFFER
    addCO2Gap();
#endif
#ifdef SUPPORT_MQTT
    publishMQTT(false, false);
#endif
}

void adjustBrightnessLoop() {
#if defined(SUPPORT_OLED) || defined(SUPPORT_TFT)
    if (isDownloadingBLE) return;

    if (shouldWakeUpDisplay) {
        wakeUpDisplay();
        shouldWakeUpDisplay = false;
    }

    // If battery pin not connected, assume it's working on external power
    if (batteryVoltage < 1) {
        workingOnExternalPower = true;
    }

    if (inMenu) {
        setDisplayBrightness(DisplayBrightness);
        return;
    }

    // Display backlight IS sleeping
    if ((actualDisplayBrightness == 0) && (actualDisplayBrightness != DisplayBrightness)) {
        if ((!displayOffOnExternalPower) && (workingOnExternalPower)) {
            setDisplayBrightness(DisplayBrightness);
        }
        if (timeToDisplayOff == 0) {
            setDisplayBrightness(DisplayBrightness);
        }
        return;
    }

    // Display backlight is NOT sleeping and brightness change detected
    if ((actualDisplayBrightness > 0) && (actualDisplayBrightness != DisplayBrightness)) {
        setDisplayBrightness(DisplayBrightness);
        publishMQTTLogData("Setting display brightness to " + String(DisplayBrightness));
    }

    // If configured not to turn off the display on external power and it's working on external power, do nothing and return (except if DisplayBrightness is 0, then turn on display))
    if ((workingOnExternalPower) && (!displayOffOnExternalPower)) {
        if (actualDisplayBrightness == 0) {
            setDisplayBrightness(DisplayBrightness);  // Exception: When USB connected (just connected) & TFT is OFF -> Turn Display ON
            // publishMQTTLogData("Turning on display on external power. Actual brightness: " + String(actualDisplayBrightness));
            // Serial.println("-->[MAIN] Turning on display on external power. Actual brightness: " + String(actualDisplayBrightness));
            // delay(10);
        }
        return;
    }

    if (timeToDisplayOff == 0) return;  // If timeToDisplayOff is 0, don't turn off the display

    if ((actualDisplayBrightness != 0) && (millis() - lastTimeButtonPressed >= timeToDisplayOff * 1000) && DisplayBrightness > 0) {
        if ((workingOnExternalPower) && (displayOffOnExternalPower)) {
            Serial.println("-->[MAIN] Turning off display on external power to save power. Actual brightness: " + String(actualDisplayBrightness));
            turnOffDisplay();
            // publishMQTTLogData("[MAIN] Turning off display on external power to save power. Actual brightness: " + String(actualDisplayBrightness));
        }
        if (!workingOnExternalPower) {
            // Serial.println("-->[MAIN] Turning off display on battery to save power. Actual brightness: " + String(actualDisplayBrightness));
            turnOffDisplay();
            // publishMQTTLogData("[MAIN] Turning off display on battery to save power. Actual brightness: " + String(actualDisplayBrightness));
            delay(10);
        }
    }
#endif
}

void setCpuFrequencyAndReinitSerial(int16_t newCpuFrequency) {
    while (Serial.available()) {
        Serial.read();
    }
    delay(100);  // time to write all data to serial
#if defined(CONFIG_IDF_TARGET_ESP32)
    Serial.end();
    setCpuFrequencyMhz(newCpuFrequency);
    Serial.begin(115200);
#endif
#if defined(CONFIG_IDF_TARGET_ESP32S3)
    setCpuFrequencyMhz(newCpuFrequency);
#endif
}

void utilityLoop() {
    return;  // Temporary disable utilityLoop
    if (isDownloadingBLE) return;
    int16_t actualCPUFrequency = getCpuFrequencyMhz();
    const int16_t highCpuFrequency = 240;
    const int16_t lowCpuFrequency = 80;

    if (workingOnExternalPower && actualCPUFrequency != highCpuFrequency) {
        setCpuFrequencyMhz(highCpuFrequency);
    } else if (!workingOnExternalPower && actualCPUFrequency != lowCpuFrequency) {
        setCpuFrequencyMhz(lowCpuFrequency);
    }

    // if (workingOnExternalPower && actualCPUFrequency != highCpuFrequency) {
    //     Serial.printf("-->[BATT] Battery voltage: %.2fV. Increasing CPU frequency to %dMHz\n", batteryVoltage, highCpuFrequency);
    //     setCpuFrequencyAndReinitSerial(highCpuFrequency);
    // } else if (!workingOnExternalPower && actualCPUFrequency != lowCpuFrequency) {
    //     Serial.printf("-->[BATT] Battery voltage: %.2fV. Decreasing CPU frequency to %dMHz\n", batteryVoltage, lowCpuFrequency);
    //     setCpuFrequencyAndReinitSerial(lowCpuFrequency);
    // }
}

void initHighPerformanceMode() {
    Serial.println("");
    Serial.println("-->**********************************************");
    Serial.println("-->[STUP]--> INITIALIZING HIGH PERFORMANCE MODE *");
    Serial.println("-->**********************************************");
    Serial.println("");
#ifdef AUTO_VERSION
    Serial.printf("\n-->[STUP] CO2 Gadget Version: %s%s Flavour: %s (Git HEAD: %s)\n", CO2_GADGET_VERSION, CO2_GADGET_REV, FLAVOUR, AUTO_VERSION);
#else
    Serial.printf("\n-->[STUP] CO2 Gadget Version: %s%s Flavour: %s\n", CO2_GADGET_VERSION, CO2_GADGET_REV, FLAVOUR);
#endif
    Serial.println("-->[STUP] Version compiled: " __DATE__ " at " __TIME__);
    Serial.println("-->[STUP] Total heap: " + String(ESP.getHeapSize()));
    Serial.println("-->[STUP] Free heap: " + String(ESP.getFreeHeap()));
    Serial.println("-->[STUP] Min Free heap: " + String(ESP.getMinFreeHeap()));
    if (ESP.getPsramSize() > 0) {
        Serial.println("-->[STUP] Total PSRAM: " + String(ESP.getPsramSize()));
        Serial.println("-->[STUP] Free PSRAM: " + String(ESP.getFreePsram()));
    } else {
        Serial.println("-->[STUP] No PSRAM available");
    }

    if (ESP.getFlashChipSize() > 0) {
        Serial.println("-->[STUP] Flash size: " + String(ESP.getFlashChipSize()));
        // Serial.println("-->[STUP] Flash speed: " + String(ESP.getFlashChipSpeed()));
        // Serial.println("-->[STUP] Flash mode: " + String(ESP.getFlashChipMode()));
    }
    delay(50);

    initPreferences();
    initThresholds();
    initBattery();
    initOutputs();
#if defined(SUPPORT_TFT) || defined(SUPPORT_OLED) || defined(SUPPORT_EINK)
    initDisplay(false);
#endif
#ifdef SUPPORT_BLE
    initBLE();
#endif
    initSensors();
    initWifi();
    wifiChanged = false;
#ifdef SUPPORT_ESPNOW
    initESPNow();
#endif
#ifdef SUPPORT_MQTT
    initMQTT();
#endif
    initButtons();
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("");
        printLargeASCII(WiFi.localIP().toString().c_str());
        Serial.println("");
    } else {
#ifdef SUPPORT_CAPTIVE_PORTAL
        initCaptivePortal();
#endif
    }
    initImprov();
    if (timeToWaitForImprov > 0) {
        Serial.println("-->[STUP] Waiting for Improv Serial " + String(timeToWaitForImprov) + " seconds...");
    } else {
        Serial.println("-->[STUP] Improv Serial enabled");
    }
#ifdef SUPPORT_CIRCULAR_BUFFER
    initCircularBuffer();
    setSensorSampleInterval(10);       // Set the default sample interval to 10 seconds
    setMovingAverageInterval(60);      // Set the default moving average interval to 60 seconds
    setLongTermBufferCapacity(1440);   // Store one day of data at 1 minute intervals
#endif
    Serial.println("-->[STUP] Ready.");
    Serial.flush();
    // WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, brown_reg_temp);  // enable brownout detector
    timeInitializationCompleted = millis();
    startTimerToDeepSleep = timeInitializationCompleted;
    Serial.println("-->[STUP] Initialization in HIGH PERFORMANCE MODE Ready.");
    Serial.println("");
    Serial.flush();
}

void initGPIOLowPower() {
    Serial.println("");
    Serial.println("-->****************************************************");
    Serial.println("-->[STUP]--> INITIALIZING LOW POWER MODE GPIO WAKE UP *");
    Serial.println("-->****************************************************");
    Serial.println("");
    co2 = deepSleepData.lastCO2Value;
    temp = deepSleepData.lastTemperatureValue;
    hum = deepSleepData.lastHumidityValue;
    interactiveMode = true;
    deepSleepEnabled = true;
#if defined(SUPPORT_TFT) || defined(SUPPORT_OLED) || defined(SUPPORT_EINK)
    handleDisplayReverseOnWake();
    initDisplay(true);
#endif
    initBattery();
    initOutputsGPIO();
#ifdef SUPPORT_BLE
    restoreBLEWakeSettingsFromRTC();
    initBLE();
#endif
    // initSensors();
    if (deepSleepData.activeWifiOnWake) {
        Serial.println("-->[STUP]--> Reconnecting to WiFi...");
        doDeepSleepWiFiConnect();
        Serial.println("-->[STUP]--> Initializing Web Server...");
        initWebServer();
        server.begin();
        Serial.println("-->[WiFi] HTTP server started");
        printWiFiStatus();
    }
    wifiChanged = false;
#ifdef SUPPORT_ESPNOW
    initESPNow();
#endif
#ifdef SUPPORT_MQTT
    initMQTT();
#endif
    initPreferences();
    initButtons();
    timeInitializationCompleted = millis();
    restartTimerToDeepSleep();
    Serial.println("-->[STUP] Going to deep sleep in: " + String((deepSleepData.waitToGoDeepSleepOn1stBoot * 1000 - (millis() - startTimerToDeepSleep)) / 1000) + " seconds");
    Serial.println("-->[STUP] deepSleepData.waitToGoDeepSleepOn1stBoot: " + String(deepSleepData.waitToGoDeepSleepOn1stBoot * 1000) + " startTimerToDeepSleep: " + String(startTimerToDeepSleep) + " millis: " + String(millis()));
    Serial.println("-->**********************************************************");
    Serial.println("-->[STUP]--> INITIALIZING LOW POWER MODE GPIO WAKE UP READY *");
    Serial.println("-->**********************************************************");
    Serial.println("");
}

void deepSleepDirectly() {
    esp_sleep_enable_timer_wakeup(10 * 1000000);
    delay(4000);
    // gpio_deep_sleep_hold_en();
    // adc_oneshot_del_unit(adc_handle); // TO-DO: Check if this is needed measuring current consumption in deep sleep
    // esp_wifi_stop();
    // esp_wifi_deinit();
    // btStop();

//   adc_power_off();
//   esp_wifi_stop();
#if defined(EINKBOARDGDEM029T94) || defined(EINKBOARDDEPG0213BN) || defined(EINKBOARDGDEW0213M21)
    // displaySleep(false);

    // Pull up pin 13 to put flash memory into deep sleep
    pinMode(13, OUTPUT);
    digitalWrite(13, HIGH);
    gpio_hold_en(gpio_num_t(13));
#endif
    gpio_deep_sleep_hold_en();

    // esp_deep_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_OFF);

    delay(1000);
    esp_deep_sleep_start();
}

void setup() {
    // deepSleepDirectly();
#ifdef TIMEDEBUG
    timerAwake.start();
    timerLightSleep.start();
    timerLightSleep.pause();
#endif
    uint32_t brown_reg_temp = READ_PERI_REG(RTC_CNTL_BROWN_OUT_REG);  // save WatchDog register
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);                        // disable brownout detector
    Serial.setDebugOutput(true);
    Serial.setTxBufferSize(1024);
    Serial.setRxBufferSize(512);
    Serial.begin(115200);
    Serial.println();
    Serial.println();
    Serial.println("-->[STUP] millis(): " + String(millis()));
    Serial.println("-->[STUP] Reset reason: (" + String(esp_reset_reason()) + ") " + getResetReason());
    Serial.println("-->[STUP] Wakeup cause: (" + String(esp_sleep_get_wakeup_cause()) + ") " + getWakeupCause());
    Serial.println("-->[STUP] lowPowerMode mode (from RTC memory): (" + String(deepSleepData.lowPowerMode) + ") " + getLowPowerModeName(deepSleepData.lowPowerMode));

    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (deepSleepData.lowPowerMode != HIGH_PERFORMANCE)) {
        if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) {
            deepSleepData.uptimeMillis += static_cast<uint64_t>(deepSleepData.timeSleeping) * 1000ULL;
        }
        ++deepSleepData.bootTimes;
        Serial.println("-->[STUP] Boot times from Deep Sleep: " + String(deepSleepData.bootTimes));
        timeToWaitForImprov = 0;

        // Reload wake flags from NVS before any wake-path handler runs.
        // This is critical for GPIO wakes (EXT0/EXT1/Touchpad) where setup()
        // calls initGPIOLowPower() before fromDeepSleep(), and initGPIOLowPower()
        // reads deepSleepData.activeWifiOnWake to decide whether to reconnect WiFi.
        // Without this early reload, corrupted RTC flags can trigger an unwanted
        // WiFi reconnect on GPIO wake.
        reloadWakeFlagsFromNVS();

        switch (esp_sleep_get_wakeup_cause()) {
            case ESP_SLEEP_WAKEUP_TIMER:
                Serial.println("-->[STUP] Initializing from deep sleep timer");
                fromDeepSleep();
                break;
            case ESP_SLEEP_WAKEUP_EXT0:
                Serial.println("-->[STUP] Initializing from deep sleep GPIO (WAKEUP_EXT0)");
                initGPIOLowPower();
                fromDeepSleep();
                Serial.println("-->[STUP] Initialization from deep sleep GPIO (WAKEUP_EXT0) completed");
                break;
            case ESP_SLEEP_WAKEUP_EXT1:
                Serial.println("-->[STUP] Initializing from deep sleep GPIO (WAKEUP_EXT1)");
                Serial.print("-->[STUP] Wake up caused because of GPIO: ");
                Serial.println((log(esp_sleep_get_ext1_wakeup_status())) / log(2), 0);
                initGPIOLowPower();
                fromDeepSleep();
                Serial.println("-->[STUP] Initialization from deep sleep GPIO (WAKEUP_EXT1) completed");
                break;
            case ESP_SLEEP_WAKEUP_TOUCHPAD:
                Serial.println("-->[STUP] Initializing from deep sleep touchpad");
                printWakeupTouchpad();
                initGPIOLowPower();
                fromDeepSleep();
                Serial.println("-->[STUP] Initialization from deep sleep touchpad completed");
                break;
            default:
                Serial.print("-->[STUP][ERROR] Initializing from unknown deep sleep cause: ");
                Serial.println(esp_sleep_get_wakeup_cause());
                delay(5000);
                initHighPerformanceMode();
                break;
        }
    } else {
        // Normal boot from any reason
        if ((esp_reset_reason() == ESP_RST_POWERON) || (esp_reset_reason() == ESP_RST_BROWNOUT) || (esp_reset_reason() == ESP_RST_SW) || (esp_reset_reason() == ESP_RST_PANIC) || (esp_reset_reason() == ESP_RST_INT_WDT) || (esp_reset_reason() == ESP_RST_TASK_WDT) || (esp_reset_reason() == ESP_RST_WDT)) {
            deepSleepData.uptimeMillis = 0;
            deepSleepData.lastWifiRSSIValid = false;
            deepSleepData.lastWifiRSSI = 0;
            Serial.println("-->[STUP] Initializing from: " + getResetReason());
            initPreferences();
            initThresholds();
            if (deepSleepData.lowPowerMode == HIGH_PERFORMANCE) {
                Serial.println("-->[STUP] Will go into high performance mode after initialization");
                delay(10);
                deepSleepEnabled = false;
                // initHighPerformanceMode();
            } else {
                Serial.println("-->[STUP] Will go into low power mode " + String(deepSleepData.waitToGoDeepSleepOn1stBoot) + " secs after initialization");
                delay(10);
                interactiveMode = true;
                deepSleepEnabled = true;
                restartTimerToDeepSleep();
            }
            initHighPerformanceMode();
        } else {
            Serial.println("-->[STUP][ERROR] No mode defined. Reset reason: " + String(esp_reset_reason()));
            printResetReason();
            delay(5000);
            ESP.restart();
            while (1) {
                delay(10);
            }
        }
    }

    if (interactiveMode) {
        Serial.println("-->[STUP] Entering interactive mode");
    } else {
        Serial.println("-->[STUP] Entering high performance mode");
    }

    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, brown_reg_temp);  // enable brownout detector
}

void loopOLD() {  // Only reached in HIGH PERFORMANCE MODE
    batteryLoop();
    // utilityLoop();
    improvLoop();
    wifiClientLoop();
    mqttClientLoop();
    sensorsLoop();
    outputsLoop();
    processPendingCommands();
    readingsLoop();
    OTALoop();
    adjustBrightnessLoop();
    buttonsLoop();
    menuLoop();
    BLELoop();
    deepSleepLoop();
}

void loop() {  // Old loop function. Not used anymore. Just for reference
    updateLoopMetrics();
    bool showDebug = false;
    static unsigned long lastDotPrintTime = 0;
    if (!inMenu && (showDebug) && (millis() - lastDotPrintTime > 3000)) {
        lastDotPrintTime = millis();
        if (!inMenu) {
            Serial.print("-->[MAIN] Looping (interactive mode: " + String(interactiveMode) + "). ");
            Serial.print("Low power mode: " + getLowPowerModeName(deepSleepData.lowPowerMode) + ". ");
            Serial.print("Deep sleep enabled: " + String(deepSleepEnabled) + ". ");
            Serial.print("Time to go into low power mode: " + String((deepSleepData.waitToGoDeepSleepOn1stBoot * 1000 - (millis() - startTimerToDeepSleep)) / 1000) + " secs. ");
            Serial.println("...");
        }
    }
    batteryLoop();
    utilityLoop();
    improvLoop();
    wifiClientLoop();
    mqttClientLoop();
    // The web handlers run in another task and only change the stored mode: apply it here,
    // before the sensors are read, because it can use the I2C sensor.
    if (deepSleepEnabled != (deepSleepData.lowPowerMode != HIGH_PERFORMANCE)) applyLowPowerModeRuntimeState();
    applyChangedSettingsToSensors();
    if (deepSleepEnabled) {
        // if ((showDebug) && (!inMenu)) Serial.println("-->[MAIN] Reading sensors in interactive mode (will go into low power mode)");
        sensorsLoop();
        deepSleepLoop();
    } else {
        // if ((showDebug) && (!inMenu)) Serial.println("-->[MAIN] Reading sensors with CO2 Gadget in high performance mode. ");
        sensorsLoop();
    }
    sensorDataLoop();
    outputsLoop();
    processPendingCommands();
    if (pendingDeepSleep) toDeepSleep();
    readingsLoop();
    OTALoop();
    adjustBrightnessLoop();
    buttonsLoop();
    menuLoop();
    BLELoop();
}
