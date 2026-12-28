#ifndef CO2_Gadget_DeepSleep_h
#define CO2_Gadget_DeepSleep_h

#include "esp32-hal-gpio.h"

/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                                    DEEP SLEEP                                     *********/
/*********                                                                                   *********/
/*****************************************************************************************************/

#include <Sensors.hpp>

const uint16_t DEEP_SLEEP_SECONDS_MIN = 15;
const uint16_t DEEP_SLEEP_SECONDS_MAX = 900;
const uint16_t DEEP_SLEEP_SECONDS_DEFAULT = 60;

#ifdef DEBUG_DEEP
#define DEEP_SLEEP_DEBUG
#endif

#ifdef DEBUG_DEEP_RTC
#define DEEP_SLEEP_DEBUG2
#endif

// CO2 sensors enum
// typedef enum {
//     CO2Sensor_NONE = -1,
//     CO2Sensor_SCD30 = 1,
//     CO2Sensor_SCD40 = 2,
//     CO2Sensor_SCD41 = 3,
//     CO2Sensor_MHZ19 = 4,
//     CO2Sensor_CM1106 = 5,
//     CO2Sensor_CM1106SL_NS = 6,
//     CO2Sensor_SENSEAIRS8 = 7,
//     CO2Sensor_DEMO = 127
// } CO2SENSORS_t;

String getLowPowerModeName(uint16_t mode) {
    switch (mode) {
        case HIGH_PERFORMANCE:
            return "HIGH_PERFORMANCE";
        case LOW_POWER:
            return "LOW_POWER";
        default:
            return "UNKNOWN";
    }
}

String getDeepSleepDataCo2SensorName() {
    switch (deepSleepData.co2Sensor) {
        case CO2Sensor_NONE:
            return "NONE";
        case CO2Sensor_SCD30:
            return "SCD30";
        case CO2Sensor_SCD40:
            return "SCD40";
        case CO2Sensor_SCD41:
            return "SCD41";
        case CO2Sensor_MHZ19:
            return "MHZ19";
        case CO2Sensor_CM1106:
            return "CM1106";
        case CO2Sensor_CM1106SL_NS:
            return "CM1106SL_NS";
        case CO2Sensor_SENSEAIRS8:
            return "SENSEAIRS8";
        case CO2Sensor_DEMO:
            return "DEMO";
        default:
            return "UNKNOWN";
    }
}

void printWakeupTouchpad() {
    touch_pad_t touchPin;
    touchPin = esp_sleep_get_touchpad_wakeup_status();

#if CONFIG_IDF_TARGET_ESP32
    switch (touchPin) {
        case 0:
            Serial.println("-->[DEEP] Touch detected on GPIO 4");
            break;
        case 1:
            Serial.println("-->[DEEP] Touch detected on GPIO 0");
            break;
        case 2:
            Serial.println("-->[DEEP] Touch detected on GPIO 2");
            break;
        case 3:
            Serial.println("-->[DEEP] Touch detected on GPIO 15");
            break;
        case 4:
            Serial.println("-->[DEEP] Touch detected on GPIO 13");
            break;
        case 5:
            Serial.println("-->[DEEP] Touch detected on GPIO 12");
            break;
        case 6:
            Serial.println("-->[DEEP] Touch detected on GPIO 14");
            break;
        case 7:
            Serial.println("-->[DEEP] Touch detected on GPIO 27");
            break;
        case 8:
            Serial.println("-->[DEEP] Touch detected on GPIO 33");
            break;
        case 9:
            Serial.println("-->[DEEP] Touch detected on GPIO 32");
            break;
        default:
            Serial.println("-->[DEEP] Wakeup not by touchpad");
            break;
    }
#else
    if (touchPin < TOUCH_PAD_MAX) {
        Serial.printf("-->[DEEP] Touch detected on GPIO %d\n", touchPin);
    } else {
        Serial.println("-->[DEEP] Wakeup not by touchpad");
    }
#endif
}

String getWakeupCause() {
    switch (esp_sleep_get_wakeup_cause()) {
        case ESP_SLEEP_WAKEUP_UNDEFINED:
            return "Undefined";
        case ESP_SLEEP_WAKEUP_ALL:
            return "All";
        case ESP_SLEEP_WAKEUP_EXT0:
            return "External signal using RTC_IO";
        case ESP_SLEEP_WAKEUP_EXT1:
            return "External signal using RTC_CNTL";
        case ESP_SLEEP_WAKEUP_TIMER:
            return "Timer";
        case ESP_SLEEP_WAKEUP_TOUCHPAD:
            return "Touchpad";
        case ESP_SLEEP_WAKEUP_ULP:
            return "ULP program";
        case ESP_SLEEP_WAKEUP_GPIO:
            return "GPIO";
        case ESP_SLEEP_WAKEUP_UART:
            return "UART";
        case ESP_SLEEP_WAKEUP_WIFI:
            return "WIFI";
        case ESP_SLEEP_WAKEUP_COCPU:
            return "COCPU int";
        case ESP_SLEEP_WAKEUP_COCPU_TRAP_TRIG:
            return "COCPU crash";
        case ESP_SLEEP_WAKEUP_BT:
            return "BT";
        default:
            return "Unknown";
    }
}

String getResetReason() {
    switch (esp_reset_reason()) {
        case ESP_RST_UNKNOWN:
            return "Unknown reset reason";
        case ESP_RST_POWERON:
            return "Power on reset";
        case ESP_RST_EXT:
            return "External reset";
        case ESP_RST_SW:
            return "Software reset";
        case ESP_RST_PANIC:
            return "Software reset due to exception/panic";
        case ESP_RST_INT_WDT:
            return "Reset due to interrupt watchdog";
        case ESP_RST_TASK_WDT:
            return "Reset due to task watchdog";
        case ESP_RST_WDT:
            return "Reset due to other watchdogs";
        case ESP_RST_DEEPSLEEP:
            return "Reset after exiting deep sleep mode";
        case ESP_RST_BROWNOUT:
            return "Brownout reset";
        case ESP_RST_SDIO:
            return "Reset over SDIO";
        default:
            return "Unknown reset reason";
    }
}

void printResetReason() {
#ifdef DEEP_SLEEP_DEBUG
    // Serial.println("-->[DEEP] Reason for reset: " + getResetReason());
#endif
}

void printRTCMemoryEnter() {
#ifdef DEEP_SLEEP_DEBUG2
    Serial.println("-->[DEEP][ENTER DeepSleep] lowPowerMode: " + String(deepSleepData.lowPowerMode));
    Serial.println("-->[DEEP][ENTER DeepSleep] co2Sensor: " + String(deepSleepData.co2Sensor));
    Serial.println("-->[DEEP][ENTER DeepSleep] waitToGoDeepSleepOn1stBoot: " + String(deepSleepData.waitToGoDeepSleepOn1stBoot));
    Serial.println("-->[DEEP][ENTER DeepSleep] timeSleeping: " + String(deepSleepData.timeSleeping));
    Serial.println("-->[DEEP][ENTER DeepSleep] gpioConfig: " + String(deepSleepData.gpioConfig));
    Serial.println("-->[DEEP][ENTER DeepSleep] waitingForDataReady: " + String(deepSleepData.waitingForDataReady));
    Serial.println("-->[DEEP][ENTER DeepSleep] cyclesLeftToWiFiConnect: " + String(deepSleepData.cyclesLeftToWiFiConnect));
    Serial.println("-->[DEEP][ENTER DeepSleep] cyclesLeftToRedrawDisplay: " + String(deepSleepData.cyclesLeftToRedrawDisplay));
    Serial.println("-->[DEEP][ENTER DeepSleep] lastCO2Value: " + String(deepSleepData.lastCO2Value));
    Serial.println("-->[DEEP][ENTER DeepSleep] lastTemperatureValue: " + String(deepSleepData.lastTemperatureValue));
    Serial.println("-->[DEEP][ENTER DeepSleep] lastHumidityValue: " + String(deepSleepData.lastHumidityValue));
    Serial.println("-->[DEEP][ENTER DeepSleep] activeBLEOnWake: " + String(deepSleepData.activeBLEOnWake));
    Serial.println("-->[DEEP][ENTER DeepSleep] activeWifiOnWake: " + String(deepSleepData.activeWifiOnWake));
    Serial.println("-->[DEEP][ENTER DeepSleep] sendMQTTOnWake: " + String(deepSleepData.sendMQTTOnWake));
    Serial.println("-->[DEEP][ENTER DeepSleep] sendESPNowOnWake: " + String(deepSleepData.sendESPNowOnWake));
    Serial.println("-->[DEEP][ENTER DeepSleep] displayOnWake: " + String(deepSleepData.displayOnWake));
    Serial.println("-->[DEEP][ENTER DeepSleep] displayReverseOnWake: " + String(deepSleepData.displayReverseOnWake));
    Serial.println("-->[DEEP][ENTER DeepSleep] Wake up times: " + String(deepSleepData.bootTimes));
#endif
}

void printRTCMemoryExit() {
#ifdef DEEP_SLEEP_DEBUG2
    Serial.println("-->[DEEP][EXIT DeepSleep] lowPowerMode: " + String(deepSleepData.lowPowerMode));
    Serial.println("-->[DEEP][EXIT DeepSleep] co2Sensor: " + String(deepSleepData.co2Sensor));
    Serial.println("-->[DEEP][EXIT DeepSleep] waitToGoDeepSleepOn1stBoot: " + String(deepSleepData.waitToGoDeepSleepOn1stBoot));
    Serial.println("-->[DEEP][EXIT DeepSleep] timeSleeping: " + String(deepSleepData.timeSleeping));
    Serial.println("-->[DEEP][EXIT DeepSleep] gpioConfig: " + String(deepSleepData.gpioConfig));
    Serial.println("-->[DEEP][EXIT DeepSleep] waitingForDataReady: " + String(deepSleepData.waitingForDataReady));
    Serial.println("-->[DEEP][EXIT DeepSleep] cyclesLeftToWiFiConnect: " + String(deepSleepData.cyclesLeftToWiFiConnect));
    Serial.println("-->[DEEP][EXIT DeepSleep] cyclesLeftToRedrawDisplay: " + String(deepSleepData.cyclesLeftToRedrawDisplay));
    Serial.println("-->[DEEP][EXIT DeepSleep] lastCO2Value: " + String(deepSleepData.lastCO2Value));
    Serial.println("-->[DEEP][EXIT DeepSleep] lastTemperatureValue: " + String(deepSleepData.lastTemperatureValue));
    Serial.println("-->[DEEP][EXIT DeepSleep] lastHumidityValue: " + String(deepSleepData.lastHumidityValue));
    Serial.println("-->[DEEP][EXIT DeepSleep] activeBLEOnWake: " + String(deepSleepData.activeBLEOnWake));
    Serial.println("-->[DEEP][EXIT DeepSleep] activeWifiOnWake: " + String(deepSleepData.activeWifiOnWake));
    Serial.println("-->[DEEP][EXIT DeepSleep] sendMQTTOnWake: " + String(deepSleepData.sendMQTTOnWake));
    Serial.println("-->[DEEP][EXIT DeepSleep] sendESPNowOnWake: " + String(deepSleepData.sendESPNowOnWake));
    Serial.println("-->[DEEP][EXIT DeepSleep] displayOnWake: " + String(deepSleepData.displayOnWake));    
    Serial.println("-->[DEEP][EXIT DeepSleep] displayReverseOnWake: " + String(deepSleepData.displayReverseOnWake));
    Serial.println("-->[DEEP][EXIT DeepSleep] Wake up times: " + String(deepSleepData.bootTimes));
#endif
}

void restartTimerToDeepSleep() {
    startTimerToDeepSleep = millis();
#ifdef DEEP_SLEEP_DEBUG
    // Serial.println("-->[DEEP] Restarting timer to deep sleep.");
#endif
}

void callbackTouch() {
    // placeholder callback function
}

uint32_t calculateBLEWakeSettingsChecksum() {
    uint32_t checksum = 2166136261UL;
    auto mixByte = [&checksum](uint8_t value) {
        checksum ^= value;
        checksum *= 16777619UL;
    };

    mixByte(static_cast<uint8_t>(bleWakeSettingsRTC.enableBLEOnWake));
    mixByte(static_cast<uint8_t>(bleWakeSettingsRTC.sensirionBLEOnWake));
    mixByte(static_cast<uint8_t>(bleWakeSettingsRTC.activeBTHomeOnWake));
    mixByte(static_cast<uint8_t>(bleWakeSettingsRTC.bthomeEncryptionOnWake));
    for (uint8_t i = 0; i < sizeof(bleWakeSettingsRTC.bthomeBindKeyOnWake); ++i) {
        mixByte(static_cast<uint8_t>(bleWakeSettingsRTC.bthomeBindKeyOnWake[i]));
    }
    for (uint8_t i = 0; i < sizeof(bleWakeSettingsRTC.bthomeSensorsOnWake); ++i) {
        mixByte(static_cast<uint8_t>((bleWakeSettingsRTC.bthomeSensorsOnWake >> (i * 8)) & 0xFF));
    }
    for (uint8_t i = 0; i < sizeof(bleWakeSettingsRTC.bthomeCounterOnWake); ++i) {
        mixByte(static_cast<uint8_t>((bleWakeSettingsRTC.bthomeCounterOnWake >> (i * 8)) & 0xFF));
    }

    return checksum;
}

void saveBLEWakeSettingsToRTC() {
#ifdef SUPPORT_BLE
    bleWakeSettingsRTC.magic = BLE_WAKE_SETTINGS_MAGIC;
    bleWakeSettingsRTC.enableBLEOnWake = enableBLE;
    bleWakeSettingsRTC.sensirionBLEOnWake = activeBLE;
#ifdef SUPPORT_BTHOME_BLE
    bleWakeSettingsRTC.activeBTHomeOnWake = activeBTHome;
    bleWakeSettingsRTC.bthomeEncryptionOnWake = bthomeEncryption;
    bleWakeSettingsRTC.bthomeSensorsOnWake = bthomeSensors;
    bleWakeSettingsRTC.bthomeCounterOnWake = bthomeCounter;
    bthomeBindKey.toCharArray(bleWakeSettingsRTC.bthomeBindKeyOnWake, sizeof(bleWakeSettingsRTC.bthomeBindKeyOnWake));
#else
    bleWakeSettingsRTC.activeBTHomeOnWake = false;
    bleWakeSettingsRTC.bthomeEncryptionOnWake = false;
    bleWakeSettingsRTC.bthomeSensorsOnWake = 0;
    bleWakeSettingsRTC.bthomeCounterOnWake = 0;
    bleWakeSettingsRTC.bthomeBindKeyOnWake[0] = '\0';
#endif
    bleWakeSettingsRTC.checksum = calculateBLEWakeSettingsChecksum();
    Serial.println("-->[DEEP] Saved BLE wake settings. magic: 0x" + String(bleWakeSettingsRTC.magic, HEX) + ", checksum: 0x" + String(bleWakeSettingsRTC.checksum, HEX) + ", actBLEOnWake: " + String(deepSleepData.activeBLEOnWake) + ", enableBLE: " + String(enableBLE) + ", activeBLE: " + String(activeBLE) + ", activeBTHome: " + String(bleWakeSettingsRTC.activeBTHomeOnWake));
#endif
}

void restoreBLEWakeSettingsFromRTC() {
#ifdef SUPPORT_BLE
    uint32_t currentBLEWakeSettingsChecksum = calculateBLEWakeSettingsChecksum();
    if ((bleWakeSettingsRTC.magic != BLE_WAKE_SETTINGS_MAGIC) || (bleWakeSettingsRTC.checksum != currentBLEWakeSettingsChecksum)) {
        uint32_t previousBLEWakeSettingsMagic = bleWakeSettingsRTC.magic;
        uint32_t previousBLEWakeSettingsChecksum = bleWakeSettingsRTC.checksum;
        preferences.begin("CO2-Gadget", false);
        enableBLE = preferences.getBool("enableBLE", true);
        activeBLE = preferences.getBool("activeBLE", true);
#ifdef SUPPORT_BTHOME_BLE
        activeBTHome = preferences.getBool("activeBTHome", false);
        bthomeEncryption = preferences.getBool("bthomeEncrypt", false);
        bthomeBindKey = preferences.getString("bthomeBindKey", "");
        bthomeSensors = preferences.getUInt("bthomeSensors", BTHOME_DEFAULT_SENSOR_MASK);
        bthomeCounter = preferences.getUInt("bthomeCounter", 0);
        bthomeCounterNeedsSeed = true;
        ensureBTHomeBindKey();
#endif
        preferences.end();
        saveBLEWakeSettingsToRTC();
        Serial.println("-->[DEEP] Restored BLE wake settings from preferences because RTC snapshot was not valid. previous magic: 0x" + String(previousBLEWakeSettingsMagic, HEX) + ", previous checksum: 0x" + String(previousBLEWakeSettingsChecksum, HEX) + ", calculated checksum: 0x" + String(currentBLEWakeSettingsChecksum, HEX));
        return;
    }
    enableBLE = bleWakeSettingsRTC.enableBLEOnWake;
    activeBLE = bleWakeSettingsRTC.sensirionBLEOnWake;
#ifdef SUPPORT_BTHOME_BLE
    activeBTHome = bleWakeSettingsRTC.activeBTHomeOnWake;
    bthomeEncryption = bleWakeSettingsRTC.bthomeEncryptionOnWake;
    bthomeSensors = bleWakeSettingsRTC.bthomeSensorsOnWake;
    bthomeCounter = bleWakeSettingsRTC.bthomeCounterOnWake;
    bthomeBindKey = String(bleWakeSettingsRTC.bthomeBindKeyOnWake);
#endif
    Serial.println("-->[DEEP] Restored BLE wake settings. magic: 0x" + String(bleWakeSettingsRTC.magic, HEX) + ", checksum: 0x" + String(bleWakeSettingsRTC.checksum, HEX) + ", actBLEOnWake: " + String(deepSleepData.activeBLEOnWake) + ", enableBLE: " + String(enableBLE) + ", activeBLE: " + String(activeBLE) + ", activeBTHome: " + String(activeBTHome));
#endif
}

uint16_t getValidatedDeepSleepSeconds() {
    if ((deepSleepData.timeSleeping < DEEP_SLEEP_SECONDS_MIN) || (deepSleepData.timeSleeping > DEEP_SLEEP_SECONDS_MAX)) {
#ifdef DEEP_SLEEP_DEBUG
        Serial.println("-->[DEEP] Invalid timeSleeping in RTC memory: " + String(deepSleepData.timeSleeping) + ". Using " + String(DEEP_SLEEP_SECONDS_DEFAULT) + " seconds.");
#endif
        deepSleepData.timeSleeping = DEEP_SLEEP_SECONDS_DEFAULT;
    }

    return deepSleepData.timeSleeping;
}

void prepareServicesForDeepSleep() {
#ifdef SUPPORT_MQTT
    disconnectMQTTForDeepSleep();
#endif

#ifdef SUPPORT_ESPNOW
    if (EspNowInititialized) {
        disableESPNow();
        delay(20);
    }
#endif

#ifdef SUPPORT_BLE
    disableBLE();
#endif

    if (WiFi.getMode() != WIFI_OFF) {
        stopWiFiForDeepSleep();
    }
}

/**
 * True when a USB host (a PC) is actively talking to the board's native USB port.
 *
 * Only available on ESP32-S3 boards using the built-in USB Serial/JTAG (HWCDC) as
 * Serial. It relies on the SOF (start-of-frame) packets that a host sends every 1 ms,
 * so a plain charger, power bank or battery never counts as a host. Every other
 * board (USB-UART bridge) has no way to know and always returns false.
 */
bool isUsbHostConnected() {
#if defined(CONFIG_IDF_TARGET_ESP32S3) && defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT && (ARDUINO_USB_MODE == 1)
    return HWCDC::isPlugged();
#else
    return false;
#endif
}

/**
 * Deep sleep powers the native USB peripheral off, so the COM port disappears from the
 * PC on every cycle (device-manager noise, broken serial monitor and uploads). While a
 * USB host is connected we therefore stay awake instead of sleeping.
 * Build with -DDEEP_SLEEP_EVEN_WITH_USB to disable this and test low power over USB.
 */
bool usbHostPreventsDeepSleep() {
#if defined(DEEP_SLEEP_EVEN_WITH_USB)
    return false;
#else
    return isUsbHostConnected();
#endif
}

// Settings last sent to the SCD30 on a timer wake, or -1 if unknown. The sensor keeps them in
// non-volatile memory, and the values read back from it are not reliable enough to decide whether to
// write them again.
typedef struct {
    int32_t altitude;
    int32_t tempOffset;  // Hundredths of a degree C
    int32_t interval;    // Seconds
} scd30Sent_t;

RTC_DATA_ATTR scd30Sent_t scd30Sent = {-1, -1, -1};

void beginSCD4xOnce();          // Defined below
void startSCD40LowPowerOnce();  // Defined below

void toDeepSleep() {
#ifdef SUPPORT_EINK
// display.hibernate();
#endif

#ifdef SUPPORT_CIRCULAR_BUFFER
    keepHistory();
#endif
    deepSleepData.uptimeMillis += millis();
    const uint16_t sleepSeconds = getValidatedDeepSleepSeconds();

#if defined(SUPPORT_TFT) || defined(SUPPORT_OLED) || defined(SUPPORT_EINK)
                deepSleepData.displayReverseOnWake = displayReverse;
#endif
    saveBLEWakeSettingsToRTC();

    if (sensors.isSensorRegistered(SENSORS::SSPS30) || sensors.isSensorRegistered(SENSORS::SSEN5X)) stopParticleSensor();

    if (deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_SCD30)) {
        // sensors.scd30.stopContinuousMeasurement();
        // The library sets its own measurement interval when it starts the sensor
        if (sensors.isSensorRegistered(SENSORS::SSCD30)) {
            scd30Sent = {-1, -1, -1};
            sensors.scd30.dataReady();  // See scd30ReadWithoutReset()
        }
    } else if (deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_SCD41)) {
        // SCD41 supports powerDown() but it kills in-progress single-shot
        // measurements. Instead, leave the sensor in idle mode and start a
        // non-blocking single-shot measurement that will complete during the
        // ESP32's deep sleep (~5s vs ~30s interval). On next wake, data is
        // already ready and can be read immediately.
        beginSCD4xOnce();
        sensors.scd4x.stopPeriodicMeasurement();
        // Start the next measurement without blocking so conversion completes
        // during deep sleep. On the next wake, scd41HandleFromDeepSleep()
        // consumes this prepared result immediately and skips its 5-second
        // conversion light sleep. The reading is therefore one sleep cycle old.
        uint16_t error = sensors.scd4x.measureSingleShot(true);
        if (error != 0) {
            Serial.println("-->[DEEP][ERROR] Failed to start SCD41 single-shot before deep sleep: " + String(error));
        }
    } else if ((deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_SCD40))) {
        startSCD40LowPowerOnce();
    }

#ifdef DEEP_SLEEP_DEBUG
    Serial.println("");
    Serial.println("-->***********************************************************************************");
    Serial.println("-->[DEEP] Going into deep sleep for " + String(sleepSeconds) + " seconds with LowPowerMode: " + String(deepSleepData.lowPowerMode) + " (" + getLowPowerModeName(deepSleepData.lowPowerMode) + ")");
    Serial.println("-->***********************************************************************************");
    Serial.println("");
#endif
    printRTCMemoryEnter();

    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);

#ifdef BTN_WAKEUP_IS_TOUCHPAD
    // Setup interrupt on Touch Pad 0 (GPIO15)
    // touchAttachInterrupt(T3, callbackTouch, 40);
    touchAttachInterrupt(BTN_WAKEUP, callbackTouch, 40);
    esp_sleep_enable_touchpad_wakeup();
#endif

    // Cut display power rail before deep sleep (TDISPLAY_S3 and boards with TFT_POWER_ON_BATTERY)
    // Without this, gpio_deep_sleep_hold_en() keeps the pin HIGH and the display drains current during sleep.
#ifdef TFT_POWER_ON_BATTERY
    setDisplayBrightness(0);                  // Shutdown backlight IC first
    delay(5);
    digitalWrite(TFT_POWER_ON_BATTERY, LOW);  // Cut display power MOSFET
    delay(5);
#endif

#if defined(EINKBOARDDEPG0213BN) || defined(EINKBOARDGDEW0213M21) || defined(EINKBOARDGDEM0213B74)
    // Pull up pin 13 to put flash memory into deep sleep
    pinMode(13, OUTPUT);
    digitalWrite(13, HIGH);
// gpio_hold_en(gpio_num_t(13));
#endif

#ifdef TIMEDEBUG
    Serial.println("-->[DEEP] Time awake: " + String(timerAwake.read()) + " ms (in light sleep for " + String(timerLightSleep.read()) + " ms)");
    Serial.println("");
    Serial.println("");
#endif
    prepareServicesForDeepSleep();
#if defined(SUPPORT_SCREENS) && defined(SUPPORT_SCREEN_FILES)
    keepScreens();  // Without the radios there is more memory to read the files
#endif
    Serial.flush();
    esp_deep_sleep_disable_rom_logging();
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    // #ifdef BTN_WAKEUP
    //     esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(BTN_WAKEUP), BTN_WAKEUP_ON);  // 1 = High, 0 = Low
    // #else

    // Configure GPIO wakeup source.
    // On ESP32-S3, ext0 wakeup uses esp_deep_sleep_enable_gpio_wakeup() (IDF 5.x LP GPIO API).
    // On classic ESP32, use esp_sleep_enable_ext0_wakeup() (RTC GPIO API).
#if CONFIG_IDF_TARGET_ESP32S3
    // ESP32-S3: use the GPIO wakeup API. On IDF 5.x this is esp_deep_sleep_enable_gpio_wakeup();
    // on older IDF the ext1 API with a single GPIO is used as a fallback.
    // Wakes on LOW level (button pressed = GND).
    if ((BTN_DWN != -1) && esp_sleep_is_valid_wakeup_gpio(static_cast<gpio_num_t>(BTN_DWN))) {
        gpio_pullup_en(static_cast<gpio_num_t>(BTN_DWN));    // ensure pull-up so pin is HIGH when idle
        gpio_pulldown_dis(static_cast<gpio_num_t>(BTN_DWN));
        // Use ext1 on ESP32-S3 (supports all GPIOs), wakeup when ALL listed GPIOs go LOW.
        esp_sleep_enable_ext1_wakeup(1ULL << BTN_DWN, ESP_EXT1_WAKEUP_ALL_LOW);
    } else if ((BTN_UP != -1) && esp_sleep_is_valid_wakeup_gpio(static_cast<gpio_num_t>(BTN_UP))) {
        gpio_pullup_en(static_cast<gpio_num_t>(BTN_UP));
        gpio_pulldown_dis(static_cast<gpio_num_t>(BTN_UP));
        esp_sleep_enable_ext1_wakeup(1ULL << BTN_UP, ESP_EXT1_WAKEUP_ALL_LOW);
    }
#else
    // Classic ESP32: only RTC-capable GPIOs can be used (0,2,4,12-15,25-27,32-39).
    if ((BTN_DWN != -1) && esp_sleep_is_valid_wakeup_gpio(static_cast<gpio_num_t>(BTN_DWN))) {
        esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(BTN_DWN), LOW);
    } else if ((BTN_UP != -1) && esp_sleep_is_valid_wakeup_gpio(static_cast<gpio_num_t>(BTN_UP))) {
        esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(BTN_UP), LOW);
    }
#ifdef BTN_WAKEUP_EXT1
    // Button only used to wake up, on a pin with an external pull-up. If it reads LOW it is pressed or
    // there is no pull-up: it would wake the device at once, so only the timer is used for this sleep.
    pinMode(BTN_WAKEUP, INPUT);
    if (digitalRead(BTN_WAKEUP) == HIGH) {
        esp_sleep_enable_ext1_wakeup(1ULL << BTN_WAKEUP, ESP_EXT1_WAKEUP_ALL_LOW);
    }
#endif
#endif
    // #endif
    esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(sleepSeconds) * 1000000ULL);
    delay(5);

    prepareServicesForDeepSleep();

#if defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT
    // On ESP32-S3 with USB CDC (HWCDC) enabled, the USB PHY can prevent deep sleep
    // or cause immediate wake-up unless fully torn down. Serial.end() stops the
    // HWCDC driver; the USB.end() call (if available) ensures the USB peripheral
    // is properly deregistered so the PHY can power down.
    Serial.end();
    delay(100);  // Allow USB PHY to finish disconnect sequence before entering deep sleep
#endif

    // Power down SPI flash/PSRAM LDO (VDDSDIO) during deep sleep.
    // ESP_PD_DOMAIN_VDDSDIO only exists on classic ESP32; on ESP32-S3 this call
    // is invalid and will trigger an abort. Guard it with the target check.
#if CONFIG_IDF_TARGET_ESP32
    esp_sleep_pd_config(ESP_PD_DOMAIN_VDDSDIO, ESP_PD_OPTION_OFF);
#endif

    // Handle any still-pending command as the LAST step before sleep — AFTER
    // prepareServicesForDeepSleep() has torn down WiFi/BLE/MQTT. Those handlers run
    // in their own FreeRTOS tasks and can set pendingCalibration at any moment while
    // the radios are up, so doing this earlier would race: a command arriving between
    // here and esp_deep_sleep_start() would be lost with volatile RAM. With the radios
    // down, the flag can no longer change. If a calibration was requested but its
    // warm-up sequence hasn't started yet (the command landed too late for
    // processPendingCommands()), kick it off now so the warm-up resumes on the next
    // wake; the sequence state itself lives in RTC and survives sleep.
    // See: https://github.com/melkati/CO2-Gadget/issues/250
    if (pendingCalibration) startPendingCalibration();
    if (pendingAmbientPressure) {
        deepSleepData.setAmbientPressureOnNextWake = true;
        deepSleepData.pendingAmbientPressureValue = ambientPressureValue;
    }

    // If the calibration just started needs continuous operation (CM1106 in low
    // power), don't sleep now — that would defeat the pause. Abort so the sensor
    // stays awake and measures continuously; deepSleepLoop() keeps the device awake
    // while calForceContinuous is set, and deep sleep resumes once calibration
    // completes. See: https://github.com/melkati/CO2-Gadget/issues/250
    if (deepSleepData.calForceContinuous) {
        Serial.println("-->[DEEP] Aborting deep sleep: calibration needs continuous operation.");
        return;
    }

#ifdef SUPPORT_EINK
    holdPanelResetPin();
#endif
    gpio_deep_sleep_hold_en();
    // adc_oneshot_del_unit(adc_handle); // TO-DO: Check if this is needed measuring current consumption in deep sleep
    esp_deep_sleep_start();
}

bool isDataReadySCD4x() {
    bool dataReadyFlag = false;
    uint16_t error = 0;
    error = sensors.scd4x.getDataReadyFlag(dataReadyFlag);
    if (error != 0) {
        Serial.println("-->[DEEP] SCD4X isDataReadySCD4x() error: " + String(error));
    }
    return dataReadyFlag;
}

#ifdef SUPPORT_MQTT
void doDeepSleepMQTTConnect() {
    if (WiFi.status() == WL_CONNECTED) {
        // Serial.printf("-->[DEEP] Initializing MQTT to broker IP: %s\n", mqttBroker.c_str());
        Serial.println("-->[DEEP] Initializing MQTT tobroker IP: " + mqttBroker);
        mqttClient.setServer(mqttBroker.c_str(), 1883);
        mqttClient.setCallback(callbackMQTT);
        mqttClient.setBufferSize(1024);
        if (mqttClient.connect((mqttClientId).c_str(), (mqttUser).c_str(), (mqttPass).c_str())) {
            // Serial.printf("connected\n");
            Serial.println("-->[DEEP] MQTT connected.");
            Serial.print("-->[DEEP] rootTopic: ");
            Serial.println(rootTopic);
        }
    } else {
        Serial.println("-->[DEEP][WARN] MQTT on wake skipped: WiFi not connected.");
    }
}
#endif // SUPPORT_MQTT

void doDeepSleepWiFiConnect() {
    initPreferences();
    bool wifiConnected = WiFi.status() == WL_CONNECTED;
    if (deepSleepData.activeWifiOnWake) {
        wifiConnected = connectToWiFi();
    }

#ifdef SUPPORT_ESPNOW
    if (deepSleepData.sendESPNowOnWake && wifiConnected) {
        initESPNow();
    }
#endif
#ifdef SUPPORT_MQTT
    if (deepSleepData.sendMQTTOnWake && wifiConnected) {
        doDeepSleepMQTTConnect();
    }
#endif
    if (deepSleepData.activateWiFiEvery > 0) {
        if (wifiConnected) {
            deepSleepData.cyclesLeftToWiFiConnect = deepSleepData.activateWiFiEvery;
        } else {
            deepSleepData.cyclesLeftToWiFiConnect = 1;
#ifdef DEEP_SLEEP_DEBUG
            Serial.println("-->[DEEP] WiFi connection failed. Will retry on next wake cycle.");
#endif
        }
    }
}

void displayFromDeepSleep(bool forceRedraw = false) {
#ifdef SUPPORT_EINK
    initDisplayFromDeepSleep(forceRedraw);
    einkDisplayUpdateFromDeepSleep = true;
    displayShowValues(forceRedraw);
    einkDisplayUpdateFromDeepSleep = false;
#endif
}

void reInitI2C() {
    // Re-Initialize I2C bus
    if (!Wire.available()) {
#if defined(CUSTOM_I2C_SDA) && defined(CUSTOM_I2C_SCL)
        Wire.begin(CUSTOM_I2C_SDA, CUSTOM_I2C_SCL);
#else
        Wire.begin();
#endif
        delay(10);
    }
    Wire.setTimeout(2000);
}

/**
 * @brief Start the I2C bus and the SCD4x driver, once per boot.
 *
 * Deep sleep wakes do not run initSensors(), and any SCD4x command sent before
 * begin() uses a null bus pointer and panics. A button wake reaches toDeepSleep()
 * without having used the sensor. After initSensors() this call changes nothing.
 */
void beginSCD4xOnce() {
    static bool started = false;
    if (started) return;
    reInitI2C();
    sensors.scd4x.begin(Wire);
    started = true;
}

/**
 * @brief Start the SCD40 low power periodic measurement, unless it is already running.
 *
 * It gives a reading about every 30 s and keeps running while the ESP32 sleeps.
 * The sensor applies its temperature offset gradually, over some minutes, and begins again
 * each time the measurement is started: restarting it on every sleep applies it only in part.
 * measurementsStarted must be false whenever something else stops it or changes its mode.
 */
void startSCD40LowPowerOnce() {
    beginSCD4xOnce();
    if (deepSleepData.measurementsStarted) return;
    sensors.scd4x.stopPeriodicMeasurement();
    deepSleepData.measurementsStarted = (sensors.scd4x.startLowPowerPeriodicMeasurement() == 0);
}

/**
 * @brief Power, wait for, and read one CM1106SL-NS measurement.
 *
 * RDY is active-low. Figure 7 documents an approximately 730 ms power-on
 * measurement cycle and permits communication once RDY goes LOW.
 * CM1106SL-NS specification, pages 4-8:
 * https://en.gassensor.com.cn/Product_files/Specifications/CM1106SL-NS%20Super%20Low%20Power%20CO2%20Sensor%20Module%20Specification.pdf
 *
 * @return True when a valid CO2 value was read before the timeout.
 */
bool cm1106HandleFromDeepSleep() {
    const uint32_t readyTimeoutMs = 2000;

    pinMode(CM1106_ENABLE_PIN, OUTPUT);
    digitalWrite(CM1106_ENABLE_PIN, HIGH);
    pinMode(CM1106_READY_PIN, INPUT);
    Serial.println("-->[DEEP] Waking up from deep sleep. Handling CM1106SL-NS");
#if defined(UART_RX_GPIO) && defined(UART_TX_GPIO)
    sensors.init(CM1106, UART_RX_GPIO, UART_TX_GPIO);
#else
    sensors.init(CM1106);
#endif

    applyMeasurementIntervalToSensors();

    // RDY LOW means the measurement is complete. Wait only while it is HIGH.
    // Start timeout accounting here so sensor/driver initialization time does
    // not consume the hardware-ready wait budget.
    const uint32_t readyWaitStartMs = millis();
    while (digitalRead(CM1106_READY_PIN) == HIGH) {
        if (millis() - readyWaitStartMs >= readyTimeoutMs) {
            Serial.println("-->[DEEP][ERROR] CM1106SL-NS RDY timeout after " + String(readyTimeoutMs) + " ms");
            digitalWrite(CM1106_ENABLE_PIN, LOW);
            return (false);
        }
        delay(10);
    }

    co2 = sensors.cm1106->get_co2();
    // Working mode A requires EN LOW after communication to power the sensor off.
    digitalWrite(CM1106_ENABLE_PIN, LOW);
    if (co2 <= 0) {
        Serial.println("-->[DEEP][ERROR] CM1106SL-NS returned an invalid CO2 value");
        return (false);
    }
    deepSleepData.lastCO2Value = co2;
    Serial.println("-->[DEEP] CO2 value: " + String(co2) + " ppm");
    return (true);
}

/**
 * @brief Consume a pending SCD41 result or create one during this wake.
 *
 * get_data_ready_status reports whether periodic or single-shot data is ready
 * for read-out. Blocking callers start measure_single_shot and light-sleep
 * during its 5000 ms conversion when no unread result exists. Non-blocking
 * timer wakes return quickly and let toDeepSleep() prepare the next result.
 * SCD4x datasheet sections 3.9.2 and 3.11.1:
 * https://sensirion.com/media/documents/48C4B7FB/67FE0194/CD_DS_SCD4x_Datasheet_D1.pdf
 *
 * @return True when a measurement was read successfully.
 */
bool scd41HandleFromDeepSleep(bool blockingMode = true) {
    uint16_t error = 0;
    uint16_t co2value = 0;
    float temperature = 0;
    float humidity = 0;

    beginSCD4xOnce();
    bool dataReady = isDataReadySCD4x();
    Serial.print("-->[DEEP] ");
    Serial.print(__func__);
    Serial.println("() Interactive mode: " + String(interactiveMode) + " Blocking mode: " + String(blockingMode) + " Data ready: " + String(dataReady));

    if (!dataReady) {
        if (!blockingMode && !interactiveMode) {
            Serial.println("-->[DEEP] SCD41 data not ready on timer wake; returning without conversion wait");
            return (false);
        }

        // The forked driver uses true to send measure_single_shot without its
        // internal blocking delay. The ESP32 then light-sleeps for conversion.
        error = sensors.scd4x.measureSingleShot(true);
        if (error != 0) {
            Serial.println("-->[DEEP][ERROR] Waking up from deep sleep. measureSingleShot() error: " + String(error));
            return (false);
        }
        esp_sleep_enable_timer_wakeup(5 * 1000000);
        Serial.flush();
#ifdef TIMEDEBUG
        timerLightSleep.resume();
#endif
        if (esp_light_sleep_start() == ESP_OK) {
            Serial.println("-->[DEEP] SCD41 conversion light sleep OK");
        } else {
            Serial.println("-->[DEEP][ERROR] SCD41 conversion light sleep failed");
#ifdef TIMEDEBUG
            timerLightSleep.pause();
#endif
            return (false);
        }
#ifdef TIMEDEBUG
        timerLightSleep.pause();
#endif
    } else {
        Serial.println("-->[DEEP] SCD41 pending measurement ready; skipping new measurement and 5-second light sleep");
    }

    // Use repeated short light sleeps instead of busy-wait to minimize power consumption.
    // Each iteration sleeps 100 ms (~0.8 mA) vs. the old busy-wait (~14 mA).
    // Timeout after 50 iterations (5 additional seconds) as a safety measure.
    uint8_t pollAttempts = 0;
    const uint8_t maxPollAttempts = 50;
    dataReady = isDataReadySCD4x();
    while (!dataReady && pollAttempts < maxPollAttempts) {
        esp_sleep_enable_timer_wakeup(100 * 1000);  // 100 ms light sleep
#ifdef TIMEDEBUG
        timerLightSleep.resume();
#endif
        if (esp_light_sleep_start() != ESP_OK) {
#ifdef TIMEDEBUG
            timerLightSleep.pause();
#endif
            Serial.println("-->[DEEP][ERROR] SCD41 poll: esp_light_sleep_start() failed — aborting poll");
            return (false);
        }
#ifdef TIMEDEBUG
        timerLightSleep.pause();
#endif
        pollAttempts++;
        dataReady = isDataReadySCD4x();
    }
    if (!dataReady) {
        Serial.println("-->[DEEP][WARN] SCD41 polling timeout after " + String(maxPollAttempts) + " attempts — aborting, will retry next wake");
        return (false);
    }
    error = sensors.scd4x.readMeasurement(co2value, temperature, humidity);
    if (error != 0) {
        Serial.println("-->[DEEP] Waking up from deep sleep. readMeasurement() error " + String(error));
        return (false);
    }
    co2 = co2value;
    temp = temperature;
    hum = humidity;
    deepSleepData.lastCO2Value = co2;
    deepSleepData.lastTemperatureValue = temp;
    deepSleepData.lastHumidityValue = hum;
    return (true);
}

/**
 * @brief Read SCD40 low-power periodic data when its internal cycle is ready.
 *
 * SCD40 produces measurements internally in low-power periodic mode. Timer
 * wakes return immediately if no data is ready; blocking callers may wait for
 * the current periodic cycle, but no single-shot command is issued.
 * SCD4x datasheet sections 3.9.1 and 3.9.2:
 * https://sensirion.com/media/documents/48C4B7FB/67FE0194/CD_DS_SCD4x_Datasheet_D1.pdf
 *
 * @return True when a periodic measurement was read successfully.
 */
bool scd40HandleFromDeepSleep(bool blockingMode = true) {
    unsigned long previousMillis = 0;
    unsigned long startTimeoutMillis = 0;
    uint16_t error = 0;
    uint16_t co2value = 0;
    float temperature = 0;
    float humidity = 0;

    // Serial.println("-->[DEEP] " + __func__ + "() Interactive mode: " + String(interactiveMode) + " Blocking mode: " + String(blockingMode));

    RTC_DATA_ATTR static uint8_t wakesWithoutData = 0;

    startSCD40LowPowerOnce();

    startTimeoutMillis = millis();
    bool dataReady = isDataReadySCD4x();
    if (!dataReady) {
        if (!blockingMode) {
            Serial.println("-->[DEEP] SCD40 periodic data not ready; returning without waiting");
            // A minute without data: the sensor may have lost power and be idle. Let toDeepSleep() start it again
            if (++wakesWithoutData * getValidatedDeepSleepSeconds() >= 60) {
                deepSleepData.measurementsStarted = false;
                wakesWithoutData = 0;
            }
            return (false);
        }
        Serial.print("-->[DEEP] Waiting for data from sensor SCD40: ");
        while (!dataReady) {
            unsigned long currentMillis = millis();
            if (currentMillis - previousMillis >= 1000) {
                previousMillis = currentMillis;
                Serial.print("+");
            }
            if (currentMillis - startTimeoutMillis >= 31000) {
                Serial.println("-->[DEEP] Timeout waiting for data from sensor SCD40");
                return (false);
            }
            Serial.flush();
            esp_sleep_enable_timer_wakeup(0.3 * 1000000);
#ifdef TIMEDEBUG
            timerLightSleep.resume();
#endif
            esp_light_sleep_start();
#ifdef TIMEDEBUG
            timerLightSleep.pause();
#endif
            dataReady = isDataReadySCD4x();
        }
        Serial.println("");
    } else {
        Serial.println("-->[DEEP] SCD40 periodic measurement ready; skipping readiness wait");
    }
    wakesWithoutData = 0;
    error = sensors.scd4x.readMeasurement(co2value, temperature, humidity);
    if (error != 0) {
        Serial.println("-->[DEEP] Waking up from deep sleep. readMeasurement() error " + String(error));
        return (false);
    }
    co2 = co2value;
    temp = temperature;
    hum = humidity;
    deepSleepData.lastCO2Value = co2;
    deepSleepData.lastTemperatureValue = temp;
    deepSleepData.lastHumidityValue = hum;
    return (true);
}

/**
 * @brief SCD30 driver that connects to a sensor which is already measuring.
 *
 * Adafruit_SCD30::begin() soft-resets the sensor. The SCD30 applies its temperature offset
 * gradually over several minutes, so a reset on every wake means it is never fully applied.
 */
class SCD30NoReset : public Adafruit_SCD30 {
   public:
    bool attach(TwoWire* wire) {
        i2c_dev = new Adafruit_I2CDevice(SCD30_I2CADDR_DEFAULT, wire);
        return i2c_dev->begin();
    }
};

/// Measurement interval in low power mode: with the sleep time as limit, there is always a
/// measurement ready on the next wake.
uint16_t scd30LowPowerInterval() {
    return max((uint16_t)2, min(measurementInterval, getValidatedDeepSleepSeconds()));
}

/// Send a setting to the SCD30 if it is not the last one sent. The sensor can reject a command while
/// it stores the previous one.
void scd30SendIfChanged(Adafruit_SCD30& scd30, const char* name, bool (Adafruit_SCD30::*set)(uint16_t), uint16_t value, int32_t& lastSent) {
    if (lastSent == value) return;
    lastSent = -1;
    calHistoryResetPending = true;
    for (uint8_t i = 1; (i <= 3) && (lastSent != value); i++) {
        if ((scd30.*set)(value)) lastSent = value;
        Serial.printf("-->[DEEP][SCD30] New %s: %u%s\n", name, value, (lastSent == value) ? "" : " (not accepted)");
        delay(50);
    }
}

/// Send the settings that changed: after a button wake the sensor is not initialized, so changes
/// saved then do not reach it.
void scd30SendChangedSettings(Adafruit_SCD30& scd30) {
    scd30SendIfChanged(scd30, "altitude offset", &Adafruit_SCD30::setAltitudeOffset, altitudeMeters, scd30Sent.altitude);
    scd30SendIfChanged(scd30, "temp offset", &Adafruit_SCD30::setTemperatureOffset, getActiveTempOffset() * 100, scd30Sent.tempOffset);
    scd30SendIfChanged(scd30, "measurement interval", &Adafruit_SCD30::setMeasurementInterval, scd30LowPowerInterval(), scd30Sent.interval);
    if ((autoSelfCalibration != appliedAutoSelfCalibration) && scd30.selfCalibrationEnabled(autoSelfCalibration)) {
        appliedAutoSelfCalibration = autoSelfCalibration;
        Serial.println("-->[DEEP][SCD30] New auto self-calibration: " + String(autoSelfCalibration));
        delay(50);
    }
}

/**
 * @brief Read the measurement the SCD30 made during deep sleep, without resetting the sensor.
 *
 * @return True when a valid measurement was read.
 */
bool scd30ReadWithoutReset() {
    SCD30NoReset scd30;
    reInitI2C();
    if (!scd30.attach(&Wire)) return (false);

    // Without a measurement ready, the next one takes one interval at most
    const int32_t currentInterval = (scd30Sent.interval > 0) ? scd30Sent.interval : measurementInterval;
    const uint32_t maxWaitMs = (min(currentInterval, (int32_t)60) + 2) * 1000;
    const uint32_t startMillis = millis();
    bool ready = scd30.dataReady();
    while (!ready && (millis() - startMillis < maxWaitMs)) {
        esp_sleep_enable_timer_wakeup(100 * 1000);  // 100 ms light sleep
        esp_light_sleep_start();
        ready = scd30.dataReady();
    }
    if (!ready) Serial.println("-->[DEEP][SCD30] No measurement ready after deep sleep");
    const bool readOK = ready && scd30.read() && (scd30.CO2 > 0);
    scd30SendChangedSettings(scd30);
    if (!ready) {
        // A new interval is not used until the current one ends, and that can be much longer: stop
        // the measurement and start it again
        scd30.stopContinuousMeasurement();
        delay(50);
        scd30.startContinuousMeasurement();
        delay(50);
    }
    // When reading the measurement is the last command before deep sleep, there is none ready on the
    // next wake and it has to wait for several seconds. Any other command avoids it.
    scd30.dataReady();
    if (!readOK) return (false);

    co2 = scd30.CO2;
    temp = scd30.temperature;
    tempFahrenheit = (temp * 1.8 + 32);
    hum = scd30.relative_humidity;
    deepSleepData.lastCO2Value = co2;
    deepSleepData.lastTemperatureValue = temp;
    deepSleepData.lastHumidityValue = hum;
    return (true);
}

/**
 * @brief Wait for the next SCD30 continuous-mode measurement when necessary.
 *
 * SCD30 runs continuously at the configured measurement interval. Data-ready
 * changes back to zero after read-out, while unread data can be overwritten by
 * a later continuous measurement. The existing bounded light-sleep wait is
 * therefore preserved rather than triggering a new measurement.
 * SCD30 Interface Description sections 1.4.1, 1.4.4 and 1.4.5:
 * https://sensirion.com/media/documents/D7CEEF4A/6165372F/Sensirion_CO2_Sensors_SCD30_Interface_Description.pdf
 *
 * @return True when the sensor library reports measurement data ready.
 */
bool scd30HandleFromDeepSleep(bool blockingMode = true) {
    static bool initialized = false;
    RTC_DATA_ATTR static bool lastReadFailed = false;
    unsigned long previousMillis = 0, startTimeoutMillis = millis();

    // Ambient pressure is sent through the sensor library, which needs its own
    // initialization. In any other case read the sensor without resetting it. A reset upsets the
    // readings for minutes: skip a failed reading, and reset only when two in a row fail.
    if (!deepSleepData.setAmbientPressureOnNextWake) {
        const bool readOK = scd30ReadWithoutReset();
        const bool resetSensor = !readOK && lastReadFailed;
        lastReadFailed = !readOK && !resetSensor;
        if (!resetSensor) return (readOK);
        startTimeoutMillis = millis();
    }

    if (!initialized) {
        calHistoryResetPending = true;
        Serial.println("-->[DEEP] " + String(__func__) + "() Interactive mode: " + String(interactiveMode) + " Blocking mode: " + String(blockingMode));
        reInitI2C();
        sensors.setDebugMode(debugSensors);
        sensors.detectI2COnly(true);
        sensors.setSampleTime(scd30LowPowerInterval());  // Also limits the wait for data below
        sensors.setOnDataCallBack(&onSensorDataOk);      // all data read callback
        sensors.setOnErrorCallBack(&onSensorDataError);  // [optional] error callback
        sensors.initCO2LowPowerMode(SENSORS::SSCD30, (LowPowerModes)LOW_POWER);
        initialized = true;
    }

#ifdef DEEP_SLEEP_DEBUG
    Serial.println("-->[DEEP][SCD30] SCD30 is not fully supported in Low Power Mode (yet)");
#endif

    // Consume an already-ready continuous measurement without an extra wait.
    if (!sensors.isDataReady()) {
        Serial.println("-->[DEEP] SCD30 continuous measurement not ready; entering bounded wait");
#ifdef DEEP_SLEEP_DEBUG
        Serial.println("-->[DEEP][SCD30] Waiting for data from sensor");
#endif
        while (!sensors.isDataReady()) {
            if (millis() - startTimeoutMillis >= (sensors.getSampleTime() + 1) * 1000) {  // If one second more than sample time then timeout
                Serial.println("-->[DEEP][SCD30][ERROR] Timeout waiting for data from sensor");
                return (false);
            }
            sensors.loop();
            if ((!sensors.isDataReady()) && (!interactiveMode)) {
                esp_sleep_enable_timer_wakeup(1 * 1000000);  // 1 second
                                                             // Serial.println("-->[DEEP] Light sleep for 1 second");
                                                             // Serial.flush();
#ifdef TIMEDEBUG
                timerLightSleep.resume();
#endif
                esp_light_sleep_start();
#ifdef TIMEDEBUG
                timerLightSleep.pause();
#endif
            }
            unsigned long currentMillis = millis();
            if (currentMillis - previousMillis >= 1000) {
                previousMillis = currentMillis;
#ifdef DEEP_SLEEP_DEBUG
                Serial.print("+");
#endif
                delay(10);
            }
        }
#ifdef DEEP_SLEEP_DEBUG
        Serial.println("");
#endif
    } else {
        Serial.println("-->[DEEP] SCD30 continuous measurement ready; skipping readiness wait");
    }

    return (true);
}

bool handleLowPowerSensors() {
    bool readOK = false;
#ifdef SUPPORT_BTHOME_BLE
    bthomeFreshMeasurements = 0;
#endif
    bool blockingMode = true;
    // Non-blocking mode for timer wakes so the wake cycle ends quickly
    // (~0.3s) when sensor data isn't ready, instead of burning ~14 mA for ~5s.
    // NOTE: deepSleepEnabled is false during timer wakes (set by menu logic),
    // so we use wakeup_cause directly instead of checking deepSleepEnabled.
    if (interactiveMode) {
        blockingMode = false;
    } else if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) {
        blockingMode = false;
    }
    // The library starts with both offsets at 0 after deep sleep, and its init writes them to the
    // sensor when they differ from the stored ones: set them before any sensor is initialized.
    sensors.setTempOffset(getActiveTempOffset());
    sensors.setCO2AltitudeOffset(altitudeMeters);
    if (deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_SCD30)) {
#ifdef DEEP_SLEEP_DEBUG
        if (!interactiveMode) Serial.println("-->[DEEP][SCD30] Waking up from deep sleep. Handling SCD30");
#endif
        readOK = scd30HandleFromDeepSleep(true);

    } else if (deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_CM1106SL_NS)) {
#ifdef DEEP_SLEEP_DEBUG
        if (!interactiveMode) Serial.println("-->[DEEP][CM1106SL-NS] Waking up from deep sleep. Handling CM1106SL_NS");
#endif
        readOK = cm1106HandleFromDeepSleep();
    } else if (deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_SCD41)) {
#ifdef DEEP_SLEEP_DEBUG
        if (!interactiveMode) Serial.println("-->[DEEP][SCD41] Waking up from deep sleep. Handling SCD41");
#endif
        readOK = scd41HandleFromDeepSleep(blockingMode);  // NOTE: must be outside #ifdef DEEP_SLEEP_DEBUG
    } else if (deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_SCD40)) {
#ifdef DEEP_SLEEP_DEBUG
        if (!interactiveMode) Serial.println("-->[DEEP][SCD40] Waking up from deep sleep. Handling SCD40");
#endif
        readOK = scd40HandleFromDeepSleep(blockingMode);  // NOTE: must be outside #ifdef DEEP_SLEEP_DEBUG
    } else {
#ifdef DEEP_SLEEP_DEBUG
        if (!interactiveMode) Serial.println("-->[DEEP][ERROR] deepSleepData.co2Sensor: Unknown");
#endif
        sensors.init();
    }
#ifdef SUPPORT_BTHOME_BLE
    if (readOK) {
        switch (deepSleepData.co2Sensor) {
            case CO2Sensor_SCD30:
            case CO2Sensor_SCD40:
            case CO2Sensor_SCD41:
                bthomeFreshMeasurements |= BTHOME_SEL_CO2 | BTHOME_SEL_TEMP | BTHOME_SEL_HUM;
                break;
            case CO2Sensor_CM1106SL_NS:
                bthomeFreshMeasurements |= BTHOME_SEL_CO2;
                break;
            default:
                break;
        }
    }
#if defined(SUPPORT_LOW_POWER_PRESSURE)
    // Pressure is cheap to obtain on wake (a single forced I2C read), unlike PM
    // which needs a multi-second fan warm-up. Re-init the BME280 and take one
    // forced sample so the sensor returns to sleep between wakes, then mark
    // pressure fresh. I2C is already up from the CO2 sensor read above.
    if (readOK && deepSleepData.hasPressureOnWake) {
        if (sensors.bme280.begin() || sensors.bme280.begin(BME280_ADDRESS_ALTERNATE)) {
            sensors.bme280.setSampling(Adafruit_BME280::MODE_FORCED,
                                       Adafruit_BME280::SAMPLING_X1,    // temperature
                                       Adafruit_BME280::SAMPLING_X1,    // pressure
                                       Adafruit_BME280::SAMPLING_NONE,  // humidity
                                       Adafruit_BME280::FILTER_OFF);
            if (sensors.bme280.takeForcedMeasurement()) {
                pressureHpa = sensors.bme280.readPressure() / 100.0f;  // Pa -> hPa
                bthomeFreshMeasurements |= BTHOME_SEL_PRESS;
            }
        }
    }
#endif
#endif
    return (readOK);
}

void handleCycleCountersOnWake() {
    if (deepSleepData.activateWiFiEvery > 0) {
        --deepSleepData.cyclesLeftToWiFiConnect;
        if (deepSleepData.cyclesLeftToWiFiConnect == 65535) deepSleepData.cyclesLeftToWiFiConnect = 0;
    }
    if (deepSleepData.redrawDisplayEveryCycles > 0) {
        --deepSleepData.cyclesLeftToRedrawDisplay;
        if (deepSleepData.cyclesLeftToRedrawDisplay == 65535) deepSleepData.cyclesLeftToRedrawDisplay = 0;
    }

#if defined(DEEP_SLEEP_DEBUG)
    Serial.println("-->[DEEP] Cycles left to connect to WiFi: " + String(deepSleepData.cyclesLeftToWiFiConnect));
    Serial.println("-->[DEEP] Display redraw cycles left: " + String(deepSleepData.cyclesLeftToRedrawDisplay));
#endif
}

void handleBLEOnWake(bool readOK) {
#ifdef SUPPORT_BLE
    if (!readOK) return;  // Starting it would advertise 0 ppm
    if (deepSleepData.activeBLEOnWake && enableBLE && (activeBLE || activeBTHome)) {
        initBLE();
        Serial.println("-->[DEEP] BLE initialized. enableBLE: " + String(enableBLE) + ", activeBLE: " + String(activeBLE) + ", activeBTHome: " + String(activeBTHome));
        bool wakePayloadPublished = publishBLE(true);
        if (!wakePayloadPublished) {
            Serial.println("-->[DEEP] BLE wake advertisement skipped because no payload was published.");
        }
#ifdef SUPPORT_BTHOME_BLE
        else if (activeBLE && activeBTHome && sensirionBLEInitialized) {
            Serial.println("-->[DEEP] Sensirion BLE wake advertisement window: " + String(BLE_WAKE_ADVERTISEMENT_MS) + " ms");
            delay(BLE_WAKE_ADVERTISEMENT_MS);
            bool bthomePrimaryAdvertised = updateBTHomeAdvertisementData(false, true, false);
            if (bthomePrimaryAdvertised) {
                Serial.println("-->[DEEP] BTHome BLE wake advertisement window: " + String(BLE_WAKE_ADVERTISEMENT_MS) + " ms");
                delay(BLE_WAKE_ADVERTISEMENT_MS);
                restoreSensirionAdvertisementData();
                updateBTHomeAdvertisementData(false, false, false);
            } else {
                Serial.println("-->[DEEP] BTHome primary wake advertisement skipped.");
            }
        }
#endif
        else {
            Serial.println("-->[DEEP] BLE wake advertisement window: " + String(BLE_WAKE_ADVERTISEMENT_MS) + " ms");
            delay(BLE_WAKE_ADVERTISEMENT_MS);
        }
    } else {
        Serial.println("-->[DEEP] BLE wake skipped. actBLEOnWake: " + String(deepSleepData.activeBLEOnWake) + ", enableBLE: " + String(enableBLE) + ", activeBLE: " + String(activeBLE) + ", activeBTHome: " + String(activeBTHome));
    }
#endif
}

void handleDisplayReverseOnWake() {
#if defined(SUPPORT_TFT) || defined(SUPPORT_OLED) || defined(SUPPORT_EINK)
    RTC_DATA_ATTR static bool lastDisplayReverseOnWake = false;
    RTC_DATA_ATTR static bool lastDisplayReverseOnWakeValid = false;
    bool displayReverseChanged = !lastDisplayReverseOnWakeValid || (lastDisplayReverseOnWake != deepSleepData.displayReverseOnWake);

    displayReverse = deepSleepData.displayReverseOnWake;
    if (displayReverseChanged) {
        setDisplayReverse(displayReverse);
        lastDisplayReverseOnWake = displayReverse;
        lastDisplayReverseOnWakeValid = true;
    }
    reverseButtons(displayReverse);
#endif
}

void handleDisplayRedrawOnWake() {
#if defined(SUPPORT_TFT) || defined(SUPPORT_OLED) || defined(SUPPORT_EINK)
    if (deepSleepData.cyclesLeftToRedrawDisplay != 0) return;
    const bool keepOn = deepSleepData.displayOnWake && (deepSleepData.redrawDisplayEveryCycles > 0);
    deepSleepData.cyclesLeftToRedrawDisplay = deepSleepData.redrawDisplayEveryCycles;
#ifdef SUPPORT_TFT
    if (!keepOn) return;  // The backlight is off during the sleep: it would only be a flash
#endif
#ifdef DEEP_SLEEP_DEBUG
    Serial.println("-->[DEEP] Updating display");
#endif
    initDisplay(true);
    displayShowValues(true);
#if defined(SUPPORT_TFT) || defined(SUPPORT_OLED)
    if (keepOn) {
#ifdef DEEP_SLEEP_DEBUG
        Serial.println("-->[DEEP] Displaying values momentarily for " + String(deepSleepData.timeToDisplayOnWake) + " seconds");
#endif
        Serial.flush();
        delay(deepSleepData.timeToDisplayOnWake * 1000);
    }
#endif
#endif
}

void handleWiFiConnectionOnWake() {
    if (deepSleepData.cyclesLeftToWiFiConnect == 0 && deepSleepData.activateWiFiEvery > 0) {
        doDeepSleepWiFiConnect();
    }
}

void handleMQTTPublishOnWake(bool readOK) {
#ifdef SUPPORT_MQTT
    if (deepSleepData.sendMQTTOnWake && WiFi.status() == WL_CONNECTED) {
#ifdef DEEP_SLEEP_DEBUG
        Serial.println("-->[DEEP] MQTT connected. Publishing measurements.");
#endif
        publishCalibrationResultMQTT();
        publishMQTT(true, readOK);
        delay(10);
    }
#endif
}

void handleESPNowPublishOnWake(bool readOK) {
#ifdef SUPPORT_ESPNOW
    if (!readOK || !deepSleepData.sendESPNowOnWake) return;
    publishESPNow(true);
    // esp_now_send() only queues the frame: let it leave before toDeepSleep() stops the radio
    for (uint8_t i = 0; (i < 20) && espNowSendPending; i++) delay(10);
#endif
}

void handleLowPowerModeOnWake() {
#ifdef DEEP_SLEEP_DEBUG
    Serial.println("-->[DEEP] Waking up from deep sleep. LowPowerMode: LOW_POWER");
#endif
#ifdef SUPPORT_BLE
    restoreBLEWakeSettingsFromRTC();
#endif
    initBattery();
    batteryLoop();
    // Deep sleep clears co2, temp and hum: without a reading in this wake they are 0
    const bool wasLost = sensorDataLost;
    const bool readOK = handleLowPowerSensors();
    if (readOK) {
        noteSensorReading();
        addSleepHistory(co2);
        // This wake produced one fresh sensor reading: add it to the calibration history
        // and apply the requested calibration, if any, once the readings are stable.
        // The state lives in RTC, so it resumes seamlessly across sleeps.
        // See: https://github.com/melkati/CO2-Gadget/issues/250
        advanceCalibrationSequence();
        if (deepSleepData.setAmbientPressureOnNextWake) {
            pendingAmbientPressure = true;
            ambientPressureValue = deepSleepData.pendingAmbientPressureValue;
            deepSleepData.setAmbientPressureOnNextWake = false;
        }
        processPendingCommands();
        displayFromDeepSleep(wasLost || (deepSleepData.cyclesLeftToRedrawDisplay == 0));
    } else if (checkSensorDataLost(getValidatedDeepSleepSeconds())) {
        displayFromDeepSleep(true);  // Only once: e-ink keeps the notice
    }
    handleBLEOnWake(readOK);
#ifdef SUPPORT_EINK
    const bool redraw = readOK;
#else
    const bool redraw = readOK || sensorDataLost;  // To show the notice
#endif
    if (redraw) {  // If not, a redraw that is due waits for the next wake
        handleDisplayRedrawOnWake();
    }
    handleWiFiConnectionOnWake();
#ifdef DEEP_SLEEP_DEBUG
    Serial.println("-->[DEEP] CO2: " + String(co2) + " CO2temp: " + String(temp) + " CO2humi: " + String(hum));
#endif
    handleMQTTPublishOnWake(readOK);
    handleESPNowPublishOnWake(readOK);
}

void fromDeepSleepTimer() {
    handleCycleCountersOnWake();

    if (deepSleepData.lowPowerMode != HIGH_PERFORMANCE) {
        handleLowPowerModeOnWake();
    }

    Serial.flush();
}

void handleWakeupCauseOnWake(esp_sleep_wakeup_cause_t wakeupCause) {
    switch (wakeupCause) {
        case ESP_SLEEP_WAKEUP_TIMER:
#ifdef DEEP_SLEEP_DEBUG
            Serial.println("-->[DEEP] Wakeup caused by timer");
#endif
            fromDeepSleepTimer();
            if (usbHostPreventsDeepSleep()) {
                // A PC is attached: keep the USB port alive instead of sleeping. This minimal
                // wake path has no full initialization, so reboot into the regular start-up,
                // which stays awake (interactive) and re-checks the USB host before sleeping.
                Serial.println("-->[DEEP] USB host connected: staying awake instead of deep sleep (rebooting into interactive mode)");
                Serial.flush();
                delay(50);
                ESP.restart();
            }
#if defined(SUPPORT_TFT)
            // For TFT displays, explicitly turn off the display before deep sleep.
            // turnOffDisplay() shuts down the backlight IC; TFT_POWER_ON_BATTERY is
            // then driven LOW inside toDeepSleep() to cut the display power rail.
            turnOffDisplay();
            delay(10);
#endif
#if defined(SUPPORT_OLED) || defined(SUPPORT_EINK)
            Serial.println("-->[DEEP] Turn display off before going to deep sleep *");
            delay(10);
            displaySleep(true);
#endif
            toDeepSleep();
            break;
        case ESP_SLEEP_WAKEUP_EXT0:
        case ESP_SLEEP_WAKEUP_EXT1:
        case ESP_SLEEP_WAKEUP_TOUCHPAD:
#ifdef DEEP_SLEEP_DEBUG
            Serial.println("-->[DEEP] Wakeup caused by external signal");
#endif
            interactiveMode = true;
            break;
        case ESP_SLEEP_WAKEUP_ULP:
#ifdef DEEP_SLEEP_DEBUG
            Serial.println("-->[DEEP] Wakeup caused by ULP program");
#endif
            break;
        default:
            Serial.println("-->[DEEP] Wakeup was not caused by deep sleep. Reason: " + String(wakeupCause));
            break;
    }
}

void reloadWakeFlagsFromNVS() {
    // Defaults must match initPreferences(): BLE=true, MQTT/WiFi=false
    if (preferences.begin("CO2-Gadget", true)) {
        deepSleepData.activeBLEOnWake = preferences.getBool("actBLEOnWake", true);
        deepSleepData.sendMQTTOnWake = preferences.getBool("actMQTTOnWake", false);
        deepSleepData.activeWifiOnWake = preferences.getBool("actWifiOnWake", false);
        preferences.end();
    } else {
        // Safe fallback: conservatively disable radios to avoid unexpected
        // power drain from corrupted RTC flags.
        Serial.println("-->[DEEP][WARN] NVS unavailable — using safe defaults (BLE=Off, MQTT=Off, WiFi=Off)");
        deepSleepData.activeBLEOnWake = false;
        deepSleepData.sendMQTTOnWake = false;
        deepSleepData.activeWifiOnWake = false;
    }
}

void fromDeepSleep() {
    esp_sleep_wakeup_cause_t wakeupCause = esp_sleep_get_wakeup_cause();

    // Belt-and-suspenders: reload flags now even though setup() already
    // called reloadWakeFlagsFromNVS() for GPIO wake paths. This catches
    // the timer-wake path and also serves as a safety net.
    reloadWakeFlagsFromNVS();

#ifdef DEEP_SLEEP_DEBUG
    printRTCMemoryExit();
    Serial.println("-->[STUP] Initializing from deep sleep mode working with sensor (" + String(deepSleepData.co2Sensor) + "): " + getDeepSleepDataCo2SensorName());
    Serial.println();
#endif
    handleDisplayReverseOnWake();
    handleWakeupCauseOnWake(wakeupCause);
}

void deepSleepLoop() {
    // Variable to store the last time Serial.print was called
    static unsigned long lastSerialPrintTime = 0;
    static unsigned long lastDotPrintTime = 0;

    // if (deepSleepData.lowPowerMode == HIGH_PERFORMANCE) return;
    if (!deepSleepEnabled) return;

    // A calibration on a sensor that needs continuous operation (CM1106) has paused
    // deep sleep; keep the device awake until the warm-up + recalibration finishes.
    // advanceCalibrationSequence() clears the flag on completion, so sleep resumes.
    // See: https://github.com/melkati/CO2-Gadget/issues/250
    if (deepSleepData.calForceContinuous) {
        restartTimerToDeepSleep();
        return;
    }

#ifdef DEEP_SLEEP_DEBUG
        // Serial.println("-->[DEEP] inMenu: " + String(inMenu));
#endif

#ifdef DEEP_SLEEP_DEBUG
    if (millis() - lastSerialPrintTime >= 5000) {  // Check if some time has passed since the last print
        if (!inMenu) {
            // Serial.println("-->[DEEP] deepSleepData.waitToGoDeepSleepOn1stBoot: " + String(deepSleepData.waitToGoDeepSleepOn1stBoot * 1000));
            // Serial.println("-->[DEEP] startTimerToDeepSleep: " + String(startTimerToDeepSleep));

            Serial.println("-->[DEEP] Waiting to go to deep sleep in: " + String((deepSleepData.waitToGoDeepSleepOn1stBoot * 1000 - (millis() - startTimerToDeepSleep)) / 1000) + " seconds");
            // Serial.println("-->[DEEP] startTimerToDeepSleep (ms): " + String(startTimerToDeepSleep) + " deepSleepData.waitToGoDeepSleepOn1stBoot (ms): " + String(deepSleepData.waitToGoDeepSleepOn1stBoot * 1000) + " Now: " + String(millis()));
            lastSerialPrintTime = millis();  // Update last print time
        }
    }

    // if ((millis() - lastDotPrintTime >= 1000)) {
    //     Serial.print(".");            // Print a dot from time to time to show that the device is alive
    //     lastDotPrintTime = millis();  // Update last print time
    // }
#endif

    if (inMenu) {
        restartTimerToDeepSleep();  // If user enters the menu, reset the timer to go to deep sleep while it's on menu
#ifdef DEEP_SLEEP_DEBUG
        // Check if enough time has passed since the last print
        if (millis() - lastSerialPrintTime >= 5000) {
            // Serial.println("-->[DEEP] startTimerToDeepSleep: " + String(startTimerToDeepSleep) + " deepSleepData.waitToGoDeepSleepOn1stBoot (ms): " + String(deepSleepData.waitToGoDeepSleepOn1stBoot)*1000 + "Now: " + String(millis()));
            Serial.println("-->[DEEP] (inMenu=TRUE) Waiting to go to deep sleep in: " + String((deepSleepData.waitToGoDeepSleepOn1stBoot * 1000 - (millis() - startTimerToDeepSleep)) / 5000) + " seconds");
            lastSerialPrintTime = millis();  // Update last print time
        }
        // if ((millis() - lastDotPrintTime >= 1000)) {
        //     Serial.print(".");            // Print a dot every loop to show that the device is alive
        //     lastDotPrintTime = millis();  // Update last print time
#endif
    } else {
#ifdef DEEP_SLEEP_DEBUG
        // Check if enough time has passed since the last print
        if (millis() - lastSerialPrintTime >= 5000) {
            // Serial.println("-->[DEEP] startTimerToDeepSleep: " + String(startTimerToDeepSleep) + " deepSleepData.waitToGoDeepSleepOn1stBoot: " + String(deepSleepData.waitToGoDeepSleepOn1stBoot) + "Now: " + String(millis()));
            Serial.println("-->[DEEP] (inMenu=FALSE) Waiting to go to deep sleep in: " + String((deepSleepData.waitToGoDeepSleepOn1stBoot * 1000 - (millis() - startTimerToDeepSleep)) / 5000) + " seconds");
            lastSerialPrintTime = millis();  // Update last print time
        }
#endif

        if (millis() - startTimerToDeepSleep >= deepSleepData.waitToGoDeepSleepOn1stBoot * 1000) {
            if (usbHostPreventsDeepSleep()) {
                // Keep the display and the USB port as they are and check again later.
                static bool usbStayAwakeLogged = false;
                if (!usbStayAwakeLogged) {
                    Serial.println("-->[DEEP] USB host connected: deep sleep postponed while it stays connected");
                    usbStayAwakeLogged = true;
                }
                restartTimerToDeepSleep();
                return;
            }
#if defined(SUPPORT_TFT) || defined(SUPPORT_OLED) || defined(SUPPORT_EINK)
#if defined(SUPPORT_TFT)
            turnOffDisplay();
            Serial.println("-->[DEEP] Display off");
#endif
            Serial.println("-->[DEEP] Display off before going to deep sleep");
            delay(20);
            displaySleep(true);
#endif
            // deepSleepData.lowPowerMode = MEDIUM_LOWPOWER;
            toDeepSleep();
        }
    }
    delay(20);  // Give time to Serial.print
}

#endif  // CO2_Gadget_DeepSleep_h
