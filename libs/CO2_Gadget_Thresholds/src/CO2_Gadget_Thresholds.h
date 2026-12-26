#ifndef CO2_Gadget_Thresholds_h
#define CO2_Gadget_Thresholds_h

#include <Preferences.h>
#include <ArduinoJson.h>

// Enum for output types
enum OutputType {
    DISPLAY_SHOW,
    MQTT_SEND,
    BLE_SEND,
    ESPNOW_SEND,
    NUM_OUTPUTS  // Number of output types
};

// Structure to hold configuration settings for each output type
struct ThresholdConfig {
    bool enabled;
    bool useOnlyInLowPower;
    uint16_t keepAlive;
    uint16_t co2ThresholdAbsolute;
    float tempThresholdAbsolute;
    float humThresholdAbsolute;
    uint16_t co2ThresholdPercentage;
    float tempThresholdPercentage;
    float humThresholdPercentage;
    uint16_t previousCO2Value;
    float previousTemperatureValue;
    float previousHumidityValue;
    bool co2CombineWithAnd;
    bool tempCombineWithAnd;
    bool humCombineWithAnd;
    uint64_t lastPublishTimeMs;
};

void printThresholdsFromNVR();

class ThresholdManager {
   private:
    ThresholdConfig thresholds[NUM_OUTPUTS];
    bool (*isLowPowerMode)();  // Tells if the device is in low power mode. nullptr: always

   public:
    ThresholdManager(bool (*isLowPowerMode)() = nullptr);
    void setThresholds(OutputType outputType, bool enabled, bool useOnlyInLowPower, uint16_t keepAlive, uint16_t co2ThresholdAbsolute, float tempThresholdAbsolute, float humThresholdAbsolute, uint16_t co2ThresholdPercentage, float tempThresholdPercentage, float humThresholdPercentage, bool co2CombineWithAnd, bool tempCombineWithAnd, bool humCombineWithAnd);
    ThresholdConfig getThresholds(OutputType outputType);
    void printThresholdsDifferences(OutputType outputType);
    void updatePreviousValues(OutputType outputType, uint16_t co2, float temp, float hum);
    bool checkAndMaybeUpdateThresholds(OutputType outputType, uint16_t co2, float temp, float hum, bool evaluateCO2 = true, bool evaluateTemp = true, bool evaluateHum = true);
    bool evaluateThresholds(OutputType outputType, uint16_t co2, float temp, float hum);
    bool evaluateThresholdsAt(OutputType outputType, uint16_t co2, float temp, float hum, uint64_t nowMs, bool evaluateCO2 = true, bool evaluateTemp = true, bool evaluateHum = true);
    void setRuntimeState(OutputType outputType, uint16_t previousCO2Value, float previousTemperatureValue, float previousHumidityValue, uint64_t lastPublishTimeMs);
    String getThresholdsAsJson(OutputType outputType);
    String getAllThresholdsAsJson();
    void saveThresholdsToNVR();
    void setThresholdsFromJSON(String response);
    void loadThresholdsFromNVR();
};

#endif // CO2_Gadget_Thresholds_h
