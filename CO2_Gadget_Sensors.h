#ifndef CO2_Gadget_Sensors_h
#define CO2_Gadget_Sensors_h

// LOW_POWER mode constants (shared with CO2_Gadget_DeepSleep.h)
#define LOW_POWER 1  // Binary: 0 = HIGH_PERFORMANCE, 1 = LOW_POWER

#include <Sensors.hpp>

#include "CO2_Gadget_ParticleFrames.h"
#include "CO2_Gadget_Thresholds.h"

// Pins of the UART sensors
#if defined(UART_RX_GPIO) && defined(UART_TX_GPIO)
const int8_t uartRxPin = UART_RX_GPIO;
const int8_t uartTxPin = UART_TX_GPIO;
#else
const int8_t uartRxPin = PMS_RX;
const int8_t uartTxPin = PMS_TX;
#endif

volatile bool pendingCalibration = false;
volatile bool newReadingsAvailable = false;

// The last value of the CO2 sensor is not repeated when it stops giving new ones. In RTC memory: in
// low power mode there is one reading per wake.
RTC_DATA_ATTR bool sensorDataLost = false;        // Too long without a new reading: there is no valid data
RTC_DATA_ATTR uint32_t lastSensorReadingSec = 0;  // Reliable uptime of the last new reading
bool sensorDataRecovered = false;                 // The next reading is the first one after a loss: publish it always
uint8_t sensorMissedReadings = 0;                 // Queries without a new reading since the last one or the last restart
uint16_t calibrationValue = 415;
uint16_t customCalibrationValue = 415;
bool pendingAmbientPressure = false;
uint16_t ambientPressureValue = 0;
RTC_DATA_ATTR uint16_t altitudeMeters = 600;  // In RTC memory: timer wakes do not load the preferences
RTC_DATA_ATTR bool autoSelfCalibration = false;  // In RTC memory: timer wakes do not load the preferences
RTC_DATA_ATTR float tempOffset = 0.0f;         // In RTC memory: timer wakes do not load the preferences
RTC_DATA_ATTR float tempOffsetLowPower = -1;   // Used in low power mode instead of tempOffset. Negative: not set, use tempOffset

volatile uint16_t co2 = 0;
volatile uint16_t previousCO2Value = 0;
float temp, hum = 0;
// Fahrenheit is derived from the reading where it is shown, so no path that sets temp can leave it stale
inline float fahrenheitFrom(float celsius) { return celsius * 1.8f + 32.0f; }
#define PM25_THRESHOLD 5  // µg/m³. The accuracy of the SPS30 up to 100 µg/m³
uint16_t pm1 = 0;   // PM1.0 (µg/m³) — from particulate sensors e.g. SPS30
uint16_t pm25 = 0;  // PM2.5 (µg/m³)
uint16_t pm4 = 0;   // PM4.0 (µg/m³) — SPS30 specific
uint16_t pm10 = 0;  // PM10  (µg/m³)
float pressureHpa = 0;  // [BTHOME-SENSEL] barometric pressure (hPa) when a PRESS-capable sensor is present
String mainDeviceSelected = "";

bool isLowPowerModeSelected();  // Defined in CO2_Gadget.ino
ThresholdManager thresholdsManager(isLowPowerModeSelected);

String sensorsGetMainDeviceSelected() {
    return mainDeviceSelected;
}

void printSensorsDetected() {
    uint16_t sensors_count = sensors.getSensorsRegisteredCount();
    uint16_t units_count = sensors.getUnitsRegisteredCount();
    Serial.println("-->[SENS] Sensors detected count\t: " + String(sensors_count));
    Serial.println("-->[SENS] Sensors units count  \t: " + String(units_count));
    Serial.print("-->[SENS] Sensors devices names\t: ");
    int i = 0;
    bool isCO2Sensor = false;
    while (sensors.getSensorsRegistered()[i++] != 0) {
        const SENSORS sensor = (SENSORS)sensors.getSensorsRegistered()[i - 1];
        Serial.print(sensors.getSensorName(sensor));
        // The CO2 sensor is the main one, whatever other sensors are registered after it
        if (sensors.getSensorGroup(sensor) == SensorGroup::SENSOR_CO2) isCO2Sensor = true;
        if (!isCO2Sensor || (sensors.getSensorGroup(sensor) == SensorGroup::SENSOR_CO2)) mainDeviceSelected = sensors.getSensorName(sensor);
        Serial.print(",");
    }
    Serial.println();
    if (mainDeviceSelected == "SCD4X") {
        Serial.print("-->[SENS] SCD4X model detected\t: ");
        sensors.scd4x.stopPeriodicMeasurement();
        mainDeviceSelected = sensors.getSCD4xModel();
        sensors.scd4x.startPeriodicMeasurement();
        Serial.println(mainDeviceSelected);
    }
}

static bool firstSensorReadingReceived = false;
static uint32_t sensorBootstrapStartMs = 0;

// Call it on every new reading, also on the ones that do not come through the sensors library
void noteSensorReading() {
    firstSensorReadingReceived = true;
    lastSensorReadingSec = (uint32_t)getReliableUptimeSeconds();
    sensorMissedReadings = 0;
    if (!sensorDataLost) return;
    Serial.println("-->[SENS] The sensor gives readings again");
    sensorDataLost = false;
    sensorDataRecovered = true;
    lastTimeMQTTPublished = 0;
}

bool isCO2SensorRegistered() {
    for (SENSORS sensor : {SENSORS::SSCD30, SENSORS::SSCD4X, SENSORS::SMHZ19, SENSORS::SCM1106, SENSORS::SAIRS8}) {
        if (sensors.isSensorRegistered(sensor)) return true;
    }
    return false;
}

// By registration: the units are registered with the first reading, which can be after sending the MQTT
// discovery (#337)
bool hasPM4() {
    return sensors.isSensorRegistered(SENSORS::SSPS30) || sensors.isSensorRegistered(SENSORS::SSEN5X);
}

bool hasI2CParticleSensor() {
    return hasPM4() || sensors.isSensorRegistered(SENSORS::SGCJA5);
}

#ifdef SUPPORT_PARTICLES_UART
ParticleFrame particlesUART;  // Last reading of the particle sensor on the serial port, if there is one

bool hasParticleSensor() {
    return hasI2CParticleSensor() || (particlesUART.sensor != PARTICLES_UART_NONE);
}

bool hasPM1() {
    return hasI2CParticleSensor() || (particlesUART.sensor == PARTICLES_UART_PLANTOWER);
}

bool hasPM10() {
    return hasParticleSensor() && (particlesUART.sensor != PARTICLES_UART_IKEA);
}
#else
bool hasParticleSensor() { return hasI2CParticleSensor(); }
bool hasPM1() { return hasI2CParticleSensor(); }
bool hasPM10() { return hasI2CParticleSensor(); }
#endif

// False on a wake from deep sleep, when the sensors are not registered
bool isOnlyParticles() {
    return hasParticleSensor() && !isCO2SensorRegistered();
}

// Temperature and humidity. All the CO2 sensors are treated as if they had them
bool hasClimate() {
    return !isOnlyParticles() || sensors.isUnitRegistered(UNIT::TEMP);
}

// Particle values are valid while they are recent: 3 readings, 90 s at least, as for the CO2 sensor
uint32_t lastParticleReadingSec = 0;
bool areParticlesValid() {
    if (lastParticleReadingSec == 0) return false;
    return (uint32_t)getReliableUptimeSeconds() - lastParticleReadingSec <= 3 * max((uint32_t)measurementInterval, (uint32_t)30);
}

// Adds PM2.5 to the result of the thresholds of an output: it also passes if PM2.5 changed enough since
// the last time, or if its sensor started or stopped giving readings
bool passesThresholds(OutputType output, bool passed) {
    static int32_t lastPM25[NUM_OUTPUTS] = {-1, -1, -1, -1};
    const int32_t value = areParticlesValid() ? pm25 : -1;
    int32_t &last = lastPM25[output];
    if (!passed && ((value < 0) == (last < 0)) && (abs(value - last) < PM25_THRESHOLD)) return false;
    last = value;
    return true;
}

// Without its sensor, a value stays at 0, which the thresholds take as a change: do not evaluate it
bool passesThresholds(OutputType output) {
    const bool climate = hasClimate();
    return passesThresholds(output, thresholdsManager.evaluateThresholdsAt(output, co2, temp, hum, millis(), !isOnlyParticles(), climate, climate));
}

void readParticles() {
    if (!sensors.isPMDataReady()) return;
    lastParticleReadingSec = max((uint32_t)1, (uint32_t)getReliableUptimeSeconds());
    pm1 = sensors.getPM1();
    pm25 = sensors.getPM25();
    pm4 = sensors.getPM4();
    pm10 = sensors.getPM10();
    if (!inMenu) Serial.printf("-->[SENS] PM1: %d PM2.5: %d PM4: %d PM10: %d µg/m³\n", pm1, pm25, pm4, pm10);
}

// Stop the fan and the laser before deep sleep (an SPS30 uses about 55 mA). The SPS30 and the SEN5x
// have the same address and the same command, so this also works before detecting them: they go on
// measuring if only the ESP32 restarts.
void stopParticleSensor() {
    Wire.beginTransmission(0x69);
    Wire.write(0x01);
    Wire.write(0x04);
    if (Wire.endTransmission() == 0) Serial.println("-->[SENS] Particle sensor stopped");
}

#ifdef SUPPORT_PARTICLES_UART
// Pin that receives the data of the particle sensor. By default, the RX pin of the UART sensors:
// define PARTICLES_RX_GPIO with another one to use it together with a UART CO2 sensor.
#ifdef PARTICLES_RX_GPIO
const int8_t particlesRxPin = PARTICLES_RX_GPIO;
const bool particlesOwnPin = true;
#else
const int8_t particlesRxPin = uartRxPin;
const bool particlesOwnPin = false;
#endif

bool particlesUARTStarted = false;

// The sensors send their readings by themselves, so only the RX pin is needed. The library uses
// Serial2 for the UART CO2 sensors.
void initParticlesUART() {
    particlesUART = ParticleFrame();
    particlesUARTStarted = particlesOwnPin || (selectedCO2Sensor == 0);
    if (deepSleepData.lowPowerMode && !interactiveMode) particlesUARTStarted = false;  // Particles are not measured in low power mode
#ifdef BTN_WAKEUP
    if (particlesRxPin == BTN_WAKEUP) particlesUARTStarted = false;
#endif
    if (!particlesUARTStarted) return;
    Serial1.begin(9600, SERIAL_8N1, particlesRxPin, -1);
    Serial.println("-->[SENS] Looking for a UART particle sensor on GPIO " + String(particlesRxPin));
}

void particlesUARTLoop() {
    static ParticleFrameReader reader;
    static uint32_t lastReadingMillis = 0;
    if (!particlesUARTStarted) return;
    bool received = false;
    ParticleFrame frame;
    for (int pending = Serial1.available(); pending > 0; pending--) {
        if (reader.push(Serial1.read(), frame)) received = true;
    }
    if (!received || hasI2CParticleSensor()) return;  // A sensor on I2C has priority

    const bool isNew = particlesUART.sensor != frame.sensor;
    particlesUART = frame;
    lastParticleReadingSec = max((uint32_t)1, (uint32_t)getReliableUptimeSeconds());
    pm1 = frame.pm1;
    pm25 = frame.pm25;
    pm4 = 0;
    pm10 = frame.pm10;
    if (isNew) {
        static const char *const names[] = {"", "Plantower", "SDS011", "IKEA Vindriktning"};
        Serial.println("-->[SENS] UART particle sensor detected: " + String(names[frame.sensor]));
        mqttDiscoverySent = false;  // Send it again, now with the particles
    }
    if (!isNew && (millis() - lastReadingMillis < measurementInterval * 1000UL)) return;
    lastReadingMillis = millis();
    if (!inMenu) Serial.printf("-->[SENS] PM1: %d PM2.5: %d PM10: %d µg/m³\n", pm1, pm25, pm10);
    if (sensors.getSensorsRegisteredCount() > 0) return;  // The library tells when there are new readings
    noteSensorReading();
#ifdef SUPPORT_BTHOME_BLE
    bthomeFreshMeasurements = BTHOME_SEL_PM1 | BTHOME_SEL_PM25 | BTHOME_SEL_PM10;  // Filtered by what the sensor measures
#endif
    newReadingsAvailable = true;
}
#endif  // SUPPORT_PARTICLES_UART

// Without any other sensor, wait for the first data of a UART one before the MQTT discovery, not to
// announce a CO2 sensor that does not exist. The IKEA Vindriktning can take about 30 s.
bool isWaitingForParticlesUART() {
#ifdef SUPPORT_PARTICLES_UART
    return particlesUARTStarted && !hasParticleSensor() && (sensors.getSensorsRegisteredCount() == 0) && (millis() < 60000);
#else
    return false;
#endif
}

void onSensorDataOk() {
    readParticles();  // Also when there is no new CO2 value
    // The library also calls here when an I2C sensor did not give a new reading, with the values of
    // the previous one. They are cleared below after using them, so now there is no CO2 value.
    if ((sensors.getCO2() == 0) && isCO2SensorRegistered()) {
        if (sensorMissedReadings < UINT8_MAX) sensorMissedReadings++;
        if (!inMenu) Serial.println("-->[SENS][WARN] No new reading from the CO2 sensor");
        return;
    }
    // Without a CO2 sensor, the particle sensor is the main one
    if (isOnlyParticles() && !(hasI2CParticleSensor() ? sensors.isPMDataReady() : areParticlesValid())) {
        if (sensorMissedReadings < UINT8_MAX) sensorMissedReadings++;
        return;
    }
    noteSensorReading();
    previousCO2Value = co2;
    co2 = sensors.getCO2();
    hum = sensors.getHumidity();
    if (hum == 0.0) hum = sensors.getCO2humi();
    temp = sensors.getTemperature();
    if (temp == 0.0) temp = sensors.getCO2temp();  // TO-DO: temp could be 0.0
    deepSleepData.lastCO2Value = co2;
    deepSleepData.lastTemperatureValue = temp;
    deepSleepData.lastHumidityValue = hum;
    if (!inMenu) {
        Serial.printf("-->[SENS] CO2: %d CO2temp: %.2f CO2humi: %.2f H: %.2f T: %.2f\n", co2, sensors.getCO2temp(), sensors.getCO2humi(), sensors.getHumidity(), sensors.getTemperature());
    }
    // [BTHOME-SENSEL] Barometric pressure from BME280-class sensors.
    if (sensors.isUnitRegistered(UNIT::PRESS)) {
        // The CanAirIO lib is inconsistent: BME280 returns Pa (~101325) while
        // BMP280/BME680 already return hPa (~1013). BTHome (and the 300-1100
        // validity range) expect hPa, so normalize: values that look like Pa
        // are divided by 100. Without this, BME280 pressure always fails the
        // validity gate and is never advertised.
        float p = sensors.getPressure();
        pressureHpa = (p > 10000.0f) ? (p / 100.0f) : p;
    }
#ifdef SUPPORT_BTHOME_BLE
    // Recompute the runtime freshness mask each read cycle so a sensor that stops
    // reporting drops out instead of advertising its last value forever (battery
    // and voltage are special-cased as always-fresh in bthomeMeasurementFresh()).
    bthomeFreshMeasurements = 0;
    if (sensors.isUnitRegistered(UNIT::CO2)) {
        bthomeFreshMeasurements |= BTHOME_SEL_CO2;
    }
    // Mirror bthomeMeasurementAvailable(): only TEMP/CO2TEMP (not bare CO2) means a
    // real temperature reading, so CO2-only sensors don't mark temp/hum fresh.
    if (sensors.isUnitRegistered(UNIT::TEMP) || sensors.isUnitRegistered(UNIT::CO2TEMP)) {
        bthomeFreshMeasurements |= BTHOME_SEL_TEMP;
    }
    if (sensors.isUnitRegistered(UNIT::HUM) || sensors.isUnitRegistered(UNIT::CO2HUM)) {
        bthomeFreshMeasurements |= BTHOME_SEL_HUM;
    }
    if (sensors.isUnitRegistered(UNIT::PRESS)) {
        bthomeFreshMeasurements |= BTHOME_SEL_PRESS;
    }
#ifdef SUPPORT_LOW_POWER
    // Remember whether a pressure sensor is present so the deep-sleep wake path
    // (SUPPORT_LOW_POWER_PRESSURE) knows it can re-read the BME280 on wake.
    deepSleepData.hasPressureOnWake = sensors.isUnitRegistered(UNIT::PRESS);
#endif
    if (areParticlesValid()) {
        bthomeFreshMeasurements |= BTHOME_SEL_PM1 | BTHOME_SEL_PM25 | BTHOME_SEL_PM4 | BTHOME_SEL_PM10;
    }
#endif
    sensors.resetAllVariables();
    newReadingsAvailable = true;
    // Serial.printf("-->[SENS] Free heap: %d\n", ESP.getFreeHeap());
}

void onSensorDataError(const char* msg) {
    if (sensorMissedReadings < UINT8_MAX) sensorMissedReadings++;
    Serial.println("-->[SENS] " + String(msg));
}

void storeSensorSelectedInRTC() {
    if (!sensorsGetMainDeviceSelected().isEmpty()) {
        Serial.println("-->[SENS] Storing main device selected to RTC Memory: [" + sensorsGetMainDeviceSelected() + "]");
        if (sensorsGetMainDeviceSelected() == "SCD40") {
            deepSleepData.co2Sensor = CO2Sensor_SCD40;
            Serial.println("-->[SENS][SCD4X] Sensor stored: CO2Sensor_SCD40");
            return;
        }

        if (sensorsGetMainDeviceSelected() == "SCD41") {
            deepSleepData.co2Sensor = CO2Sensor_SCD41;
            Serial.println("-->[SENS][SCD4X] Sensor stored: CO2Sensor_SCD41");
            return;
        }

        // UART sensors by registration: the library has its own names for them ("SAIRS8")
        if (sensors.isSensorRegistered(SENSORS::SCM1106)) {
            char softver[CM1106_LEN_SOFTVER];
            sensors.cm1106->get_software_version(softver);
            String softverStr(softver);
            Serial.println("-->[SENS][CM1106] Sensor stored: CO2Sensor_CM1106");
            // Serial.println("-->[SENS-CM1106] CM1106 version detected 1\t: " + softverStr);

            if (softverStr.length() >= 10 && softverStr.endsWith("SL-NS")) {
                deepSleepData.co2Sensor = CO2Sensor_CM1106SL_NS;
                Serial.println("-->[SENS][CM1106] Sensor stored: CO2Sensor_CM1106SL_NS");
            } else {
                deepSleepData.co2Sensor = CO2Sensor_CM1106;
            }
            return;
        }

        if ((sensorsGetMainDeviceSelected()) == "SCD30") {
            deepSleepData.co2Sensor = CO2Sensor_SCD30;
            Serial.println("-->[SENS][SCD30] Sensor stored: CO2Sensor_SCD30");
            return;
        }

        if (sensors.isSensorRegistered(SENSORS::SMHZ19)) {
            deepSleepData.co2Sensor = CO2Sensor_MHZ19;
            Serial.println("-->[SENS][MHZ19] Sensor stored: CO2Sensor_MHZ19");
            return;
        }

        if (sensors.isSensorRegistered(SENSORS::SAIRS8)) {
            deepSleepData.co2Sensor = CO2Sensor_SENSEAIRS8;
            Serial.println("-->[SENS][SENSEAIRS8] Sensor stored: CO2Sensor_SENSEAIRS8");
            return;
        }

        if ((sensorsGetMainDeviceSelected()) == "NONE") {
            deepSleepData.co2Sensor = CO2Sensor_NONE;
            Serial.println("-->[SENS][NONE][ERROR] Sensor stored: CO2Sensor_NONE");
            delay(10000);
            return;
        }
    }
}

void initSCD30SensorLowPower() {
    return;
#ifndef Wire1
    if (!sensors.scd30.begin()) return;
#else
    if (!sensors.scd30.begin() && !sensors.scd30.begin(SCD30_I2CADDR_DEFAULT, &Wire1, SCD30_CHIP_ID)) return;
#endif
}

void initSensorsLowPower() {
    const int8_t None = -1, AUTO = 0, MHZ19 = 4, CM1106 = 5, SENSEAIRS8 = 6, DEMO = 127;
    stopParticleSensor();  // Not used in low power mode
    if (deepSleepData.lowPowerMode == SENSORS::SSCD30) {
        Serial.println("-->[SENS] Trying to init CO2 sensor in Low Power Mode: SCD30");
        initSCD30SensorLowPower();
        return;
    }

    if (selectedCO2Sensor == AUTO) {
        Serial.println("-->[SENS] Trying to init CO2 sensor in Low Power Mode: AutoSensor (I2C)");
        sensors.initCO2LowPowerMode(SENSORS::Auto, (LowPowerModes)LOW_POWER);  // Always use LOW_POWER internally regardless of the binary lowPowerMode value
        return;
    }

    Serial.println("-->[SENS] Trying to init CO2 sensor in Low Power Mode: " + sensors.getSensorName(static_cast<SENSORS>(selectedCO2Sensor)));
    displayNotification("-->[SENS][ERROR] Init sensors", "Low Power Mode not supported for this sensor", notifyError);
    while (1) {
        Serial.println("-->[SENS][ERROR] Low Power Mode not supported for this sensor " + sensors.getSensorName(static_cast<SENSORS>(selectedCO2Sensor)));
        delay(10000);
    }
}

uint16_t cm1106PeriodSeconds = 0;  // Real measurement period of the CM1106, 0 if unknown

// Measurement intervals, in seconds, accepted for the detected CO2 sensor.
struct IntervalRange {
    uint16_t minSeconds;
    uint16_t maxSeconds;
};

IntervalRange getMeasurementIntervalRange() {
    switch (deepSleepData.co2Sensor) {
        case CO2Sensor_SCD30:       return {2, 1800};  // Limits of the sensor
        case CO2Sensor_SCD40:
        case CO2Sensor_SCD41:       return {5, 3600};  // It measures every 5 s
        case CO2Sensor_CM1106:
        case CO2Sensor_CM1106SL_NS: return {2, 600};   // Its driver rejects longer periods
        default:                    return {2, 3600};
    }
}

uint16_t limitMeasurementInterval(int32_t seconds) {
    const IntervalRange range = getMeasurementIntervalRange();
    return constrain(seconds, (int32_t)range.minSeconds, (int32_t)range.maxSeconds);
}

/**
 * @brief Apply the current measurementInterval to the active CO2 sensor.
 *
 * Centralised single source of truth for setting the sampling interval on
 * the physical sensor. Call this after any runtime change to
 * measurementInterval (web UI, serial menu, JSON import, etc.) and from
 * every init path (normal boot, low-power wake).
 *
 * Per-sensor dispatch:
 * - Generic (any sensor):          sensors.setSampleTime(measurementInterval)
 * - CM1106:                         additionally set_measurement_period()
 * - SCD30 (future, see #247):      additionally setMeasurementInterval()
 */
void applyMeasurementIntervalToSensors() {
    static uint16_t appliedInterval = 0;  // Every save of the preferences comes here, changed or not
    if (appliedInterval != measurementInterval) calHistoryResetPending = true;
    appliedInterval = measurementInterval;
    sensors.setSampleTime(measurementInterval);
    Serial.println("-->[SENS] Applied measurementInterval: " + String(measurementInterval) + "s to " + sensors.getSensorName(static_cast<SENSORS>(selectedCO2Sensor)));

    // CM1106 and CM1106SL_NS (values 5 and 6) both need the additional
    // hardware-level set_measurement_period() call.
    if (selectedCO2Sensor == 5 || selectedCO2Sensor == 6) {
#ifdef UART_RX_GPIO
        if (sensors.cm1106 != nullptr) {
            sensors.cm1106->set_measurement_period(measurementInterval, 1);
            int16_t period;
            uint8_t smooth;
            if (sensors.cm1106->get_measurement_period(&period, &smooth)) cm1106PeriodSeconds = period;
            Serial.println("-->[SENS] CM1106 measurement period set to: " + String(period) + "s smooth: " + String(smooth));
        }
#endif
    }
    // SCD30 will need setMeasurementInterval() here once implemented (#247)
}

// Values already set in the sensor. In RTC memory, so a button wake can tell if they changed.
RTC_DATA_ATTR uint16_t appliedAltitudeMeters = 0;
RTC_DATA_ATTR float appliedTempOffset = 0;
RTC_DATA_ATTR bool appliedAutoSelfCalibration = false;

// Apply the automatic self-calibration (ASC for SCD30/SCD4x, ABC for MH-Z19).
// The SCD41 is the only sensor read with single shots (low power mode), and it counts
// each shot as 5 minutes: the library needs the real interval to scale the ASC periods.
// 0 means periodic measurement. See: https://github.com/melkati/CO2-Gadget/issues/250
void applyAutoSelfCalibration() {
    const bool singleShot = (deepSleepData.lowPowerMode != HIGH_PERFORMANCE) && (deepSleepData.co2Sensor == CO2Sensor_SCD41);
    appliedAutoSelfCalibration = autoSelfCalibration;
    // The library leaves the SCD4x in its 5 s mode: toDeepSleep() has to start the low power one again
    if (sensors.isSensorRegistered(SENSORS::SSCD4X)) deepSleepData.measurementsStarted = false;
    sensors.setAutoSelfCalibration(appliedAutoSelfCalibration, singleShot ? getValidatedDeepSleepSeconds() : 0);
}

// Asleep, the board and the sensor give off much less heat, so low power mode can have its own offset
float getActiveTempOffset() {
    const bool useLowPower = (deepSleepData.lowPowerMode != HIGH_PERFORMANCE) && (tempOffsetLowPower >= 0);
    return useLowPower ? tempOffsetLowPower : tempOffset;
}

void initSensors() {
    const int8_t None = -1, AUTO = 0, MHZ19 = 4, CM1106 = 5, SENSEAIRS8 = 6, DEMO = 127;
    int16_t period;
    uint8_t smooth;

// Initialize sensors
#ifdef I2C_SDA&& defined(I2C_SCL)
    Wire.begin(I2C_SDA, I2C_SCL);
#else
    Wire.begin();
#endif
    Wire.setTimeout(2000);

    Serial.println("-->[SENS] Detecting sensors...");
#ifdef SUPPORT_PARTICLES_UART
    if (particlesUARTStarted) Serial1.end();  // Before a UART CO2 sensor uses the same pin
    particlesUARTStarted = false;
#endif
    deepSleepData.measurementsStarted = false;       // The library starts the SCD4x in its 5 s mode
    sensors.setOnDataCallBack(&onSensorDataOk);      // all data read callback
    sensors.setOnErrorCallBack(&onSensorDataError);  // [optional] error callback
    sensors.setDebugMode(debugSensors);              // [optional] debug mode
    appliedTempOffset = getActiveTempOffset();
    sensors.setTempOffset(appliedTempOffset);
    sensors.setCO2AltitudeOffset(altitudeMeters);
    appliedAltitudeMeters = altitudeMeters;
    calHistoryResetPending = true;
    // sensors.setAutoSelfCalibration(false); // TO-DO: Implement in CanAirIO Sensors Lib
    applyMeasurementIntervalToSensors();

    Serial.println("-->[SENS] Selected CO2 Sensor: " + sensors.getSensorName(static_cast<SENSORS>(selectedCO2Sensor)));
    Serial.println("-->[SENS] Measurement Interval: " + String(sensors.getSampleTime()));
    // setBLEHistoryInterval(sampleInterval);

    if ((deepSleepData.lowPowerMode) && (!interactiveMode)) {
        displayNotification("Init sensors", "Trying Low Power Mode: " + String(deepSleepData.lowPowerMode), notifyInfo);
        Serial.println("-->[SENS] Trying to init sensors in Low Power Mode: " + String(deepSleepData.lowPowerMode));
        initSensorsLowPower();
    } else {
        displayNotification("Init sensors", notifyInfo);
        if (selectedCO2Sensor == AUTO) {
            Serial.println("-->[SENS] Trying to init CO2 sensor: AutoSensor (I2C)");
            sensors.detectI2COnly(true);
            sensors.init();
            // The SCD4x driver sets a 5 s sample time when it starts periodic
            // measurement: apply the configured interval again.
            applyMeasurementIntervalToSensors();
        } else if (selectedCO2Sensor == MHZ19) {
            Serial.println("-->[SENS] Trying to init CO2 sensor: MHZ19(A/B/C/D)");
            sensors.detectI2COnly(false);
            sensors.init(MHZ19, uartRxPin, uartTxPin);
        } else if (selectedCO2Sensor == CM1106) {
            Serial.println("-->[SENS] Trying to init CO2 sensor: CM1106");
            sensors.detectI2COnly(false);
#ifdef CM1106_ENABLE_PIN
            pinMode(CM1106_ENABLE_PIN, OUTPUT);
            digitalWrite(CM1106_ENABLE_PIN, HIGH);
#endif
#ifdef CM1106_READY_PIN
            pinMode(CM1106_READY_PIN, INPUT);
#endif
            sensors.init(CM1106, uartRxPin, uartTxPin);
            sensors.cm1106->set_working_status(CM1106_CONTINUOUS_MEASUREMENT);
            sensors.cm1106->get_measurement_period(&period, &smooth);
            Serial.println("-->[SENS] CM1106 period before: " + String(period) + " smooth: " + String(smooth));
            applyMeasurementIntervalToSensors();
            if (sensors.cm1106->get_measurement_period(&period, &smooth)) cm1106PeriodSeconds = period;
            Serial.println("-->[SENS] CM1106 period after: " + String(period) + " smooth: " + String(smooth));
            // sensors.cm1106->set_working_status(CM1106_SINGLE_MEASUREMENT);
        } else if (selectedCO2Sensor == SENSEAIRS8) {
            Serial.println("-->[SENS] Trying to init CO2 sensor: SENSEAIRS8");
            sensors.detectI2COnly(false);
            sensors.init(SENSEAIRS8, uartRxPin, uartTxPin);
        }
    }

    printSensorsDetected();
    storeSensorSelectedInRTC();

    // The stored interval may come from another sensor, or from a version that did not check it
    const uint16_t validInterval = limitMeasurementInterval(measurementInterval);
    if (validInterval != measurementInterval) {
        measurementInterval = validInterval;
        applyMeasurementIntervalToSensors();
    }

    // Once the sensor is registered and its model is known. initSensors() runs on cold boot
    // or when another sensor is selected; deep sleep wakes keep the setting stored in it.
    applyAutoSelfCalibration();
    firstSensorReadingReceived = false;
    sensorBootstrapStartMs = millis();
    lastSensorReadingSec = (uint32_t)getReliableUptimeSeconds();  // Time to give the first reading
#ifdef SUPPORT_PARTICLES_UART
    initParticlesUART();
#endif
}

// Start the SCD4x again if it is silent. After losing its power for a moment it answers, but it is
// idle and with the settings of its permanent memory, so send them too. Nothing is written there.
// The SCD30 resumes by itself, and its commands do write; UART sensors always measure.
void restartSilentSCD4x() {
    static uint32_t lastAttemptMillis = 0;
    if (!sensorMissedReadings || !sensors.isSensorRegistered(SENSORS::SSCD4X)) return;
    if ((uint32_t)getReliableUptimeSeconds() - lastSensorReadingSec < 30) return;
    if (lastAttemptMillis && (millis() - lastAttemptMillis < 60000)) return;
    lastAttemptMillis = millis();
    sensorMissedReadings = 0;  // Not again until another query fails: a restart discards the measurement in progress
    calHistoryResetPending = true;
    uint16_t error = sensors.scd4x.stopPeriodicMeasurement();
    if (!error) {
        sensors.scd4x.setSensorAltitude(appliedAltitudeMeters);
        sensors.scd4x.setTemperatureOffset(appliedTempOffset);
        if (ambientPressureValue) sensors.scd4x.setAmbientPressure(ambientPressureValue);
        error = sensors.scd4x.startPeriodicMeasurement();
        deepSleepData.measurementsStarted = false;  // Not in the low power mode of the SCD40
    }
    Serial.println("-->[SENS][WARN] SCD4x without readings. Measurement started again, error: " + String(error));
}

// Send the altitude, the temperature offset and the automatic self-calibration to the sensor after
// they are changed from the web or the menu, or when the power mode needs another offset. Call it
// from loop(): the web handlers run in another task and the sensor may be in use.
void applyChangedSettingsToSensors() {
    const float newTempOffset = getActiveTempOffset();
    const bool altitudeChanged = (altitudeMeters != appliedAltitudeMeters);
    const bool tempOffsetChanged = (newTempOffset != appliedTempOffset);
    const bool autoSelfCalChanged = (autoSelfCalibration != appliedAutoSelfCalibration);
    // Wait until the menu is closed: the SCD30 stores every value in its non-volatile memory
    if (inMenu || (!altitudeChanged && !tempOffsetChanged && !autoSelfCalChanged)) return;
    // A button wake from deep sleep does not initialize the sensors. For the SCD30 that is not
    // needed: the next timer wake sends them without the reset that alters its readings.
    const bool notInitialized = (sensors.getSensorsRegisteredCount() == 0);
    if (notInitialized && (deepSleepData.co2Sensor == CO2Sensor_SCD30)) return;
    if (altitudeChanged) Serial.println("-->[SENS] Applying new altitude: " + String(altitudeMeters) + " m");
    if (tempOffsetChanged) Serial.println("-->[SENS] Applying new temperature offset: " + String(newTempOffset, 1));
    if (autoSelfCalChanged) Serial.println("-->[SENS] Applying new auto self-calibration: " + String(autoSelfCalibration));
    if (notInitialized) {
        initSensors();
        return;
    }
    calHistoryResetPending = true;
    if (altitudeChanged) {
        appliedAltitudeMeters = altitudeMeters;
        sensors.setCO2AltitudeOffset(appliedAltitudeMeters);
    }
    if (tempOffsetChanged) {
        appliedTempOffset = newTempOffset;
        sensors.setTempOffset(appliedTempOffset);
    }
    if (autoSelfCalChanged) {
        delay(50);  // The SCD30 can reject a command while it stores the previous one
        applyAutoSelfCalibration();
    }
}

void sensorSCD30LoopLowPower() {
    Serial.println("-->[DEEP] " + String(__func__) + "()");
}

void sensorCM1106SL_NSLoopLowPower() {
    Serial.println("-->[DEEP] " + String(__func__) + "()");
}

void sensorSCD4XLoopLowPower() {
    bool dataReadyFlag = false;
    uint16_t error = 0;
    uint16_t co2value = 0;
    float temperature = 0;
    float humidity = 0;

    // Do not call getSCD4xModel() here: the sensor rejects it during periodic measurement

    error = sensors.scd4x.getDataReadyFlag(dataReadyFlag);
    if (error != 0) {
        Serial.printf("-->[DEEP] SCD4X sensorSCD4XLoopLowPower() --> getDataReadyFlag() error: %d\n", error);
    }

    if (dataReadyFlag) {
        error = sensors.scd4x.readMeasurement(co2value, temperature, humidity);
        if (error != 0) {
            Serial.printf("-->[DEEP] sensorSCD4XLoopLowPower() error: %d\n", error);
        } else {
            Serial.printf("-->[SENS] CO2: %d CO2temp: %.2f CO2humi: %.2f H: %.2f T: %.2f\n", co2value, temperature, humidity, humidity, temperature);
            co2 = co2value;
            temp = temperature;
            hum = humidity;
        }
    }
}

void sensorsLoopLowPower() {
    if (deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_SCD30)) {
        // Serial.println("sensorsLoopLowPower() SCD30");
        sensorSCD30LoopLowPower();
    } else if (deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_CM1106SL_NS)) {
        // Serial.println("sensorsLoopLowPower() CM1106SL_NS");
        sensorCM1106SL_NSLoopLowPower();
    } else if (deepSleepData.co2Sensor == static_cast<CO2SENSORS_t>(CO2Sensor_SCD41)) {
        // Serial.println("sensorsLoopLowPower() SCD41");
        sensorSCD4XLoopLowPower();
    }
}

void sensorsLoop() {
    static unsigned long lastDotPrintTime = 0;
    static unsigned long sensorWarmupStart = 0;
    static bool sensorWarmupDone = false;
    static uint32_t lastBootstrapPollMs = 0;
    if (isDownloadingBLE) return;
#ifdef SUPPORT_PARTICLES_UART
    particlesUARTLoop();
#endif
    // Warmup: skip first ~5s of sensor.loop() after boot to let the sensor
    // produce its first measurement before we ask for data. The SCD41 needs
    // ~5s after begin() before the first reading is available; calling loop()
    // earlier triggers a "No data from any sensor!" warning from the library.
    // This is harmless for other sensor types (they just return sooner).
    if (!sensorWarmupDone) {
        if (sensorWarmupStart == 0) sensorWarmupStart = millis();
        if (millis() - sensorWarmupStart < 5000) return;
        sensorWarmupDone = true;
    }
    if ((!interactiveMode) && (deepSleepData.lowPowerMode != HIGH_PERFORMANCE) && (!deepSleepData.calForceContinuous)) {
        if (millis() - lastDotPrintTime >= 100) {
            Serial.print("[-]");  // Print a - every loop to show that the device is alive
            lastDotPrintTime = millis();
        }
        sensorsLoopLowPower();
    } else if (!buzzerBeeping) {  // Avoid affecting beep sound (also continuous reads while a calibration paused deep sleep)
        const uint32_t nowMs = millis();
        if (!firstSensorReadingReceived && measurementInterval > 1 && nowMs - sensorBootstrapStartMs < 30000 &&
            (interactiveMode || deepSleepData.lowPowerMode == HIGH_PERFORMANCE) && esp_reset_reason() != ESP_RST_DEEPSLEEP &&
            (sensors.isSensorRegistered(SENSORS::SSCD30) || sensors.isSensorRegistered(SENSORS::SSCD4X))) {
            // Change only the library's polling timer; setSampleTime() also reprograms the SCD30.
            if (nowMs - lastBootstrapPollMs <= 1000) return;
            lastBootstrapPollMs = nowMs;
            sensors.sample_time = 1;
            sensors.loop();
            sensors.sample_time = measurementInterval;
            return;
        }
        // if (millis() - lastDotPrintTime >= 100) {
        //     Serial.print("[+] ");        // Print a + every loop to show that the device is alive
        //     lastDotPrintTime = millis();
        // }
        sensors.loop();
    }
}

#endif  // CO2_Gadget_Sensors_h
