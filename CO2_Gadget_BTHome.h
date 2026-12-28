#ifndef CO2_Gadget_BTHome_h
#define CO2_Gadget_BTHome_h

#if defined(SUPPORT_BLE) && defined(SUPPORT_BTHOME_BLE)

#include <esp_mac.h>
#include <esp_random.h>
#include <mbedtls/ccm.h>

static constexpr uint8_t BTHOME_DEVICE_INFO = 0x44;            // BTHome v2, irregular/trigger based, not encrypted.
static constexpr uint8_t BTHOME_DEVICE_INFO_ENCRYPTED = 0x45;  // BTHome v2, irregular/trigger based, encrypted.
static constexpr uint16_t BTHOME_UUID = 0xFCD2;
static constexpr uint8_t BTHOME_ENCRYPTION_KEY_SIZE = 16;
static constexpr uint8_t BTHOME_ENCRYPTION_MIC_SIZE = 4;
static constexpr uint8_t BTHOME_ENCRYPTION_NONCE_SIZE = 13;
static constexpr uint8_t BTHOME_COUNTER_SAVE_INTERVAL = 64;
static constexpr uint32_t BTHOME_COUNTER_NVS_RESERVE = 4096;
static constexpr uint16_t BTHOME_ADV_INTERVAL = 320;  // 200 ms, in 0.625 ms units.
static uint8_t bthomePacketId = 0;
static uint8_t bthomeCounterSaveSkips = 0;
static std::string bthomeCachedServiceData;
static bool bthomeCachedServiceDataValid = false;

int16_t encodeBTHomeTemperature(float value) {
    return static_cast<int16_t>(round(value * 100.0f));
}

uint16_t encodeBTHomeHumidity(float value) {
    return static_cast<uint16_t>(round(value * 100.0f));
}

uint16_t encodeBTHomeBatteryVoltage(float value) {
    if (value <= 0.0f) {
        return 0;
    }
    uint32_t millivolts = static_cast<uint32_t>(round(value * 1000.0f));
    if (millivolts > UINT16_MAX) {
        return UINT16_MAX;
    }
    return static_cast<uint16_t>(millivolts);
}

// [BTHOME-SENSEL] BTHome Pressure object 0x04: uint24, factor 0.01, unit hPa.
uint32_t encodeBTHomePressure(float hpa) {
    if (hpa <= 0.0f) {
        return 0;
    }
    double raw = static_cast<double>(hpa) * 100.0;
    if (raw > 16777215.0) {
        return 16777215;  // uint24 max
    }
    return static_cast<uint32_t>(llround(raw));
}

uint8_t getBTHomeBatteryLevel() {
    if (batteryLevel == 0) {
        return 100;
    }
    if (batteryLevel > 100) {
        return 100;
    }
    return batteryLevel;
}

void appendBTHomeUInt8(std::string &payload, uint8_t value) {
    payload.push_back(static_cast<char>(value));
}

void appendBTHomeUInt16(std::string &payload, uint16_t value) {
    payload.push_back(static_cast<char>(value & 0xFF));
    payload.push_back(static_cast<char>((value >> 8) & 0xFF));
}

void appendBTHomeInt16(std::string &payload, int16_t value) {
    appendBTHomeUInt16(payload, static_cast<uint16_t>(value));
}

// [BTHOME-SENSEL] little-endian uint24 (used by Pressure 0x04).
void appendBTHomeUInt24(std::string &payload, uint32_t value) {
    payload.push_back(static_cast<char>(value & 0xFF));
    payload.push_back(static_cast<char>((value >> 8) & 0xFF));
    payload.push_back(static_cast<char>((value >> 16) & 0xFF));
}

bool decodeHexNibble(char c, uint8_t &value) {
    if ((c >= '0') && (c <= '9')) {
        value = c - '0';
        return true;
    }
    if ((c >= 'a') && (c <= 'f')) {
        value = c - 'a' + 10;
        return true;
    }
    if ((c >= 'A') && (c <= 'F')) {
        value = c - 'A' + 10;
        return true;
    }
    return false;
}

bool decodeBTHomeBindKey(uint8_t key[BTHOME_ENCRYPTION_KEY_SIZE]) {
    String normalizedKey = bthomeBindKey;
    normalizedKey.trim();
    normalizedKey.replace(" ", "");
    normalizedKey.replace(":", "");
    normalizedKey.replace("-", "");

    if (normalizedKey.length() != BTHOME_ENCRYPTION_KEY_SIZE * 2) {
        return false;
    }

    for (uint8_t i = 0; i < BTHOME_ENCRYPTION_KEY_SIZE; ++i) {
        uint8_t high;
        uint8_t low;
        if (!decodeHexNibble(normalizedKey[i * 2], high) || !decodeHexNibble(normalizedKey[i * 2 + 1], low)) {
            return false;
        }
        key[i] = (high << 4) | low;
    }

    return true;
}

void appendBTHomeCounter(std::string &payload, uint32_t counter) {
    appendBTHomeUInt16(payload, static_cast<uint16_t>(counter & 0xFFFF));
    appendBTHomeUInt16(payload, static_cast<uint16_t>((counter >> 16) & 0xFFFF));
}

uint32_t getBTHomeCounterNVSValue() {
    if (!bthomeEncryption) {
        return bthomeCounter;
    }
    if (UINT32_MAX - bthomeCounter < BTHOME_COUNTER_NVS_RESERVE) {
        return UINT32_MAX;
    }
    return bthomeCounter + BTHOME_COUNTER_NVS_RESERVE;
}

void saveBTHomeCounter(bool force) {
    if (!bthomeEncryption) {
        return;
    }
    if (!force && (++bthomeCounterSaveSkips < BTHOME_COUNTER_SAVE_INTERVAL)) {
        return;
    }

    bthomeCounterSaveSkips = 0;
    preferences.begin("CO2-Gadget", false);
    preferences.putUInt("bthomeCounter", getBTHomeCounterNVSValue());
    preferences.end();
}

void seedBTHomeCounter() {
    if (!bthomeEncryption) {
        return;
    }
    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && !bthomeCounterNeedsSeed) {
        return;
    }

    uint32_t counterJump = (esp_random() & 0x0FFF) + 1;
    bthomeCounter += counterJump;
    saveBTHomeCounter(true);
    bthomeCounterNeedsSeed = false;
}

bool getBTHomeMacAddress(uint8_t mac[6]) {
    return esp_read_mac(mac, ESP_MAC_BT) == ESP_OK;
}

bool encryptBTHomePayload(const std::string &plainPayload, std::string &encryptedPayload) {
    uint8_t key[BTHOME_ENCRYPTION_KEY_SIZE];
    if (!decodeBTHomeBindKey(key)) {
        Serial.println("-->[BLE ] BTHome encryption enabled but bind key is invalid. Expected 32 hex characters.");
        return false;
    }

    uint8_t mac[6];
    if (!getBTHomeMacAddress(mac)) {
        Serial.println("-->[BLE ] Could not read Bluetooth MAC address for BTHome encryption.");
        return false;
    }

    ++bthomeCounter;

    uint8_t nonce[BTHOME_ENCRYPTION_NONCE_SIZE];
    memcpy(nonce, mac, sizeof(mac));
    nonce[6] = 0xD2;
    nonce[7] = 0xFC;
    nonce[8] = BTHOME_DEVICE_INFO_ENCRYPTED;
    nonce[9] = static_cast<uint8_t>(bthomeCounter & 0xFF);
    nonce[10] = static_cast<uint8_t>((bthomeCounter >> 8) & 0xFF);
    nonce[11] = static_cast<uint8_t>((bthomeCounter >> 16) & 0xFF);
    nonce[12] = static_cast<uint8_t>((bthomeCounter >> 24) & 0xFF);

    std::string cipherText(plainPayload.length(), '\0');
    uint8_t mic[BTHOME_ENCRYPTION_MIC_SIZE];

    mbedtls_ccm_context ccm;
    mbedtls_ccm_init(&ccm);
    int result = mbedtls_ccm_setkey(&ccm, MBEDTLS_CIPHER_ID_AES, key, BTHOME_ENCRYPTION_KEY_SIZE * 8);
    if (result == 0) {
        result = mbedtls_ccm_encrypt_and_tag(&ccm,
                                             plainPayload.length(),
                                             nonce,
                                             sizeof(nonce),
                                             nullptr,
                                             0,
                                             reinterpret_cast<const unsigned char *>(plainPayload.data()),
                                             reinterpret_cast<unsigned char *>(&cipherText[0]),
                                             mic,
                                             sizeof(mic));
    }
    mbedtls_ccm_free(&ccm);

    if (result != 0) {
        Serial.println("-->[BLE ] BTHome encryption failed with mbedTLS error: " + String(result));
        return false;
    }

    encryptedPayload.reserve(1 + cipherText.length() + 4 + BTHOME_ENCRYPTION_MIC_SIZE);
    appendBTHomeUInt8(encryptedPayload, BTHOME_DEVICE_INFO_ENCRYPTED);
    encryptedPayload += cipherText;
    appendBTHomeCounter(encryptedPayload, bthomeCounter);
    encryptedPayload.append(reinterpret_cast<const char *>(mic), sizeof(mic));
    saveBTHomeCounter(false);
    return true;
}

// [BTHOME-SENSEL] ---- Availability-aware, user-selectable BTHome measurements ----
// The advertised set is the intersection of (user selection `bthomeSensors`) AND
// (sensor availability) AND (fits the BLE service-data budget). `priority` decides
// what is kept when the selection does not all fit (lower = kept first).
struct BTHomeMeasurementDef {
    uint32_t bit;
    const char *key;
    const char *label;
    uint8_t objectId;
    uint8_t totalBytes;  // object-id byte + data bytes
    uint8_t priority;    // 1 = highest
    const char *group;   // "core" | "optional" | "nonnative" (no standard BTHome object)
};

// Stored in ascending object-id order (also the order emitted into the payload). PM1.0/PM4.0 have no
// BTHome object; they use non-standard IDs (0xEE/0xEF) emitted LAST so a receiver parses every standard
// object before it stops at the unknown tail (Home Assistant won't show them).
static const BTHomeMeasurementDef BTHOME_MEASUREMENTS[] = {
    {BTHOME_SEL_BATTERY, "battery",     "Battery",         0x01, 2, 4,  "core"},
    {BTHOME_SEL_TEMP,    "temperature", "Temperature",     0x02, 3, 2,  "core"},
    {BTHOME_SEL_HUM,     "humidity",    "Humidity",        0x03, 3, 3,  "core"},
    {BTHOME_SEL_PRESS,   "pressure",    "Pressure",        0x04, 4, 6,  "optional"},
    {BTHOME_SEL_VOLTAGE, "voltage",     "Battery Voltage", 0x0C, 3, 8,  "optional"},
    {BTHOME_SEL_PM25,    "pm25",        "PM2.5",           0x0D, 3, 5,  "optional"},
    {BTHOME_SEL_PM10,    "pm10",        "PM10",            0x0E, 3, 7,  "optional"},
    {BTHOME_SEL_CO2,     "co2",         "CO2",             0x12, 3, 1,  "core"},
    {BTHOME_SEL_PM1,     "pm1",         "PM1.0",           0xEE, 3, 9,  "nonnative"},
    {BTHOME_SEL_PM4,     "pm4",         "PM4.0",           0xEF, 3, 10, "nonnative"},
};
static const size_t BTHOME_MEASUREMENT_COUNT = sizeof(BTHOME_MEASUREMENTS) / sizeof(BTHOME_MEASUREMENTS[0]);

// Usable BTHome service-data bytes: 31-byte legacy advert - 3 (flags AD) - 4 (service-data
// AD header) = 24. Conservative for a BTHome-only primary advert; scan-response mode has ~27.
static constexpr uint8_t BTHOME_MAX_SERVICE_DATA = 24;

// Each particle sensor measures only some of the sizes
bool hasBTHomeParticles(uint32_t bit) {
    if (bit == BTHOME_SEL_PM1) return hasPM1();
    if (bit == BTHOME_SEL_PM4) return hasPM4();
    if (bit == BTHOME_SEL_PM10) return hasPM10();
    return hasParticleSensor();
}

bool bthomeMeasurementAvailable(uint32_t bit) {
    bool retainedCO2 = false;
    bool retainedCO2TempHum = false;
#ifdef SUPPORT_LOW_POWER
    if (esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_UNDEFINED) {
        switch (deepSleepData.co2Sensor) {
            case CO2Sensor_SCD30:
            case CO2Sensor_SCD40:
            case CO2Sensor_SCD41:
                retainedCO2 = true;
                retainedCO2TempHum = true;
                break;
            case CO2Sensor_CM1106SL_NS:
            case CO2Sensor_CM1106:
            case CO2Sensor_MHZ19:
            case CO2Sensor_SENSEAIRS8:
                retainedCO2 = true;
                break;
            default:
                break;
        }
    }
#endif
    switch (bit) {
        case BTHOME_SEL_CO2:
            return sensors.isUnitRegistered(UNIT::CO2) || retainedCO2;
        case BTHOME_SEL_TEMP:
            // Only sensors that actually report temperature register TEMP/CO2TEMP
            // (SCD30/SCD4x, MH-Z19). CO2-only sensors (CM1106/S8) register just
            // UNIT::CO2, so we must NOT infer temperature from it or we would
            // advertise a bogus 0 C. retainedCO2TempHum covers the SCD deep-sleep wake.
            return sensors.isUnitRegistered(UNIT::TEMP) || sensors.isUnitRegistered(UNIT::CO2TEMP) ||
                   retainedCO2TempHum;
        case BTHOME_SEL_HUM:
            // Likewise, only SCD-class sensors register HUM/CO2HUM; CO2-only and
            // MH-Z19 do not, so UNIT::CO2 alone must not imply humidity.
            return sensors.isUnitRegistered(UNIT::HUM) || sensors.isUnitRegistered(UNIT::CO2HUM) ||
                   retainedCO2TempHum;
        case BTHOME_SEL_PRESS:
#ifdef SUPPORT_LOW_POWER
            // On a deep-sleep wake the full sensor stack is not re-initialised.
            // Pressure is only obtainable on wake when the firmware is built to
            // re-read the BME280 (SUPPORT_LOW_POWER_PRESSURE); otherwise it is
            // unavailable while low-power mode is enabled.
            if (deepSleepData.lowPowerMode != HIGH_PERFORMANCE) {
#ifdef SUPPORT_LOW_POWER_PRESSURE
                return deepSleepData.hasPressureOnWake || sensors.isUnitRegistered(UNIT::PRESS);
#else
                return false;
#endif
            }
#endif
            return sensors.isUnitRegistered(UNIT::PRESS);
        case BTHOME_SEL_PM25:
        case BTHOME_SEL_PM10:
        case BTHOME_SEL_PM1:
        case BTHOME_SEL_PM4:
#ifdef SUPPORT_LOW_POWER
            // Particulate sensors need a multi-second fan warm-up that does not
            // fit the ~0.3 s deep-sleep wake budget, so they are never sampled on
            // wake. Report unavailable whenever low-power mode is enabled.
            if (deepSleepData.lowPowerMode != HIGH_PERFORMANCE) {
                return false;
            }
#endif
            return hasBTHomeParticles(bit);
        case BTHOME_SEL_BATTERY:
            return true;  // battery level is always encodable
        case BTHOME_SEL_VOLTAGE:
            return hasBattery;
        default:
            return false;
    }
}

// Reason a measurement is currently unavailable, for the UI/serial annotation.
// Returns "" when available, "lowpower" when the hardware is present but the
// active low-power mode blocks sampling it on a deep-sleep wake, otherwise
// "notdetected". Lets the UI say "not advertised in low-power mode" instead of
// the misleading "not detected" for a sensor the device actually has.
const char *bthomeUnavailableReason(uint32_t bit) {
    if (bthomeMeasurementAvailable(bit)) {
        return "";
    }
#ifdef SUPPORT_LOW_POWER
    if (deepSleepData.lowPowerMode != HIGH_PERFORMANCE) {
        bool present = false;
        switch (bit) {
            case BTHOME_SEL_PM25:
            case BTHOME_SEL_PM10:
            case BTHOME_SEL_PM1:
            case BTHOME_SEL_PM4:
                present = hasBTHomeParticles(bit);
                break;
            case BTHOME_SEL_PRESS:
                present = sensors.isUnitRegistered(UNIT::PRESS) || deepSleepData.hasPressureOnWake;
                break;
            default:
                break;
        }
        if (present) {
            return "lowpower";
        }
    }
#endif
    return "notdetected";
}

bool bthomeMeasurementFresh(uint32_t bit) {
    if ((bit == BTHOME_SEL_BATTERY) || (bit == BTHOME_SEL_VOLTAGE)) {
        return true;
    }
    return (bthomeFreshMeasurements & bit) != 0;
}

bool bthomeMeasurementValid(uint32_t bit) {
    if (!bthomeMeasurementFresh(bit)) {
        return false;
    }
    switch (bit) {
        case BTHOME_SEL_CO2:
            return (co2 >= 400) && (co2 <= 5000);
        case BTHOME_SEL_TEMP:
            return (temp >= -40) && (temp <= 85);
        case BTHOME_SEL_HUM:
            return (hum >= 0) && (hum <= 100);
        case BTHOME_SEL_PRESS:
            return (pressureHpa >= 300.0f) && (pressureHpa <= 1100.0f);
        case BTHOME_SEL_PM25:
        case BTHOME_SEL_PM10:
        case BTHOME_SEL_PM1:
        case BTHOME_SEL_PM4:
            return true;
        case BTHOME_SEL_BATTERY:
            return batteryLevel <= 100;
        case BTHOME_SEL_VOLTAGE:
            return hasBattery && (batteryVoltage >= 1.0f) && (batteryVoltage <= 6.0f);
        default:
            return false;
    }
}

void appendBTHomeMeasurement(std::string &payload, uint32_t bit) {
    switch (bit) {
        case BTHOME_SEL_BATTERY:
            appendBTHomeUInt8(payload, 0x01);
            appendBTHomeUInt8(payload, getBTHomeBatteryLevel());
            break;
        case BTHOME_SEL_TEMP:
            appendBTHomeUInt8(payload, 0x02);
            appendBTHomeInt16(payload, encodeBTHomeTemperature(temp));
            break;
        case BTHOME_SEL_HUM:
            appendBTHomeUInt8(payload, 0x03);
            appendBTHomeUInt16(payload, encodeBTHomeHumidity(hum));
            break;
        case BTHOME_SEL_PRESS:
            appendBTHomeUInt8(payload, 0x04);
            appendBTHomeUInt24(payload, encodeBTHomePressure(pressureHpa));
            break;
        case BTHOME_SEL_VOLTAGE:
            appendBTHomeUInt8(payload, 0x0C);
            appendBTHomeUInt16(payload, encodeBTHomeBatteryVoltage(batteryVoltage));
            break;
        case BTHOME_SEL_PM25:
            appendBTHomeUInt8(payload, 0x0D);
            appendBTHomeUInt16(payload, pm25);
            break;
        case BTHOME_SEL_PM10:
            appendBTHomeUInt8(payload, 0x0E);
            appendBTHomeUInt16(payload, pm10);
            break;
        case BTHOME_SEL_CO2:
            appendBTHomeUInt8(payload, 0x12);
            appendBTHomeUInt16(payload, static_cast<uint16_t>(co2));
            break;
        case BTHOME_SEL_PM1:  // non-standard object id (no BTHome PM1.0); emitted last
            appendBTHomeUInt8(payload, 0xEE);
            appendBTHomeUInt16(payload, pm1);
            break;
        case BTHOME_SEL_PM4:  // non-standard object id (no BTHome PM4.0); emitted last
            appendBTHomeUInt8(payload, 0xEF);
            appendBTHomeUInt16(payload, pm4);
            break;
        default:
            break;
    }
}

// Bytes available for the measurement objects (excludes device-info, packet-id, counter, MIC).
uint8_t bthomeMeasurementsBudget(bool encrypted, bool includePacketId) {
    uint8_t overhead = encrypted ? (1 + 4 + BTHOME_ENCRYPTION_MIC_SIZE) : (1 + (includePacketId ? 2 : 0));
    return (BTHOME_MAX_SERVICE_DATA > overhead) ? (BTHOME_MAX_SERVICE_DATA - overhead) : 0;
}

// Pick, by priority and budget, which selected measurements are currently eligible.
uint32_t bthomeFitMask(bool encrypted, bool includePacketId, uint8_t *outUsedBytes = nullptr) {
    uint8_t budget = bthomeMeasurementsBudget(encrypted, includePacketId);
    uint8_t used = 0;
    uint32_t included = 0;
    for (uint8_t prio = 1; prio <= BTHOME_MEASUREMENT_COUNT; ++prio) {
        for (size_t i = 0; i < BTHOME_MEASUREMENT_COUNT; ++i) {
            const BTHomeMeasurementDef &m = BTHOME_MEASUREMENTS[i];
            if (m.priority != prio) {
                continue;
            }
            if ((bthomeSensors & m.bit) && bthomeMeasurementAvailable(m.bit) &&
                bthomeMeasurementValid(m.bit) && (used + m.totalBytes <= budget)) {
                used += m.totalBytes;
                included |= m.bit;
            }
            break;
        }
    }
    if (outUsedBytes) {
        *outUsedBytes = used;
    }
    return included;
}

// Replaces the CO2-mandatory isValidBLEMeasurement() gate for BTHome: true when at least one
// selected, available, non-battery measurement is in range (so environment-only units advertise).
bool isValidBTHomeMeasurement() {
    for (size_t i = 0; i < BTHOME_MEASUREMENT_COUNT; ++i) {
        const BTHomeMeasurementDef &m = BTHOME_MEASUREMENTS[i];
        if ((m.bit == BTHOME_SEL_BATTERY) || (m.bit == BTHOME_SEL_VOLTAGE)) {
            continue;
        }
        if ((bthomeSensors & m.bit) && bthomeMeasurementAvailable(m.bit) &&
            bthomeMeasurementValid(m.bit)) {
            return true;
        }
    }
    return false;
}

struct BTHomePayloadFit {
    uint8_t usedBytes;
    uint8_t budgetBytes;
    uint8_t fittedCount;
    uint8_t availableSelectedCount;
    uint8_t totalSelectedCount;
};

BTHomePayloadFit computeBTHomePayloadFit(bool encrypted) {
    BTHomePayloadFit fit = {};
    bool includePacketId = !encrypted;
    fit.budgetBytes = bthomeMeasurementsBudget(encrypted, includePacketId);
    uint32_t included = bthomeFitMask(encrypted, includePacketId, &fit.usedBytes);
    for (size_t i = 0; i < BTHOME_MEASUREMENT_COUNT; ++i) {
        const BTHomeMeasurementDef &m = BTHOME_MEASUREMENTS[i];
        if (!(bthomeSensors & m.bit)) {
            continue;
        }
        fit.totalSelectedCount++;
        if (bthomeMeasurementAvailable(m.bit) && bthomeMeasurementValid(m.bit)) {
            fit.availableSelectedCount++;
        }
        if (included & m.bit) {
            fit.fittedCount++;
        }
    }
    return fit;
}

void printBTHomePayloadProjection() {
    BTHomePayloadFit fit = computeBTHomePayloadFit(bthomeEncryption);
    String msg = "-->[BLE ] BTHome payload (" + String(bthomeEncryption ? "encrypted" : "plain") + "): " +
                 String(fit.usedBytes) + "/" + String(fit.budgetBytes) + " bytes, " +
                 String(fit.fittedCount) + " of " + String(fit.availableSelectedCount) + " valid selected sensors fit";
    if (fit.totalSelectedCount > fit.availableSelectedCount) {
        msg += " (" + String(fit.totalSelectedCount - fit.availableSelectedCount) + " selected, unavailable or without a valid reading)";
    }
    if (fit.availableSelectedCount > fit.fittedCount) {
        msg += " (" + String(fit.availableSelectedCount - fit.fittedCount) + " selected valid measurements skipped because the payload is full)";
    }
    Serial.println(msg);
}

void appendBTHomeSensorsJson(JsonDocument &doc) {
    JsonArray arr = doc["bthomeSensors"].to<JsonArray>();
    uint32_t includedPlain = bthomeFitMask(false, true);
    uint32_t includedEnc = bthomeFitMask(true, false);
    for (size_t i = 0; i < BTHOME_MEASUREMENT_COUNT; ++i) {
        const BTHomeMeasurementDef &m = BTHOME_MEASUREMENTS[i];
        JsonObject o = arr.add<JsonObject>();
        o["key"] = m.key;
        o["label"] = m.label;
        o["obj"] = m.objectId;
        o["bytes"] = m.totalBytes;
        o["prio"] = m.priority;
        o["group"] = m.group;
        o["native"] = strcmp(m.group, "nonnative") != 0;
        bool available = bthomeMeasurementAvailable(m.bit);
        bool valid = available && bthomeMeasurementValid(m.bit);
        o["available"] = available;
        o["valid"] = valid;
        o["unavailableReason"] = bthomeUnavailableReason(m.bit);  // "" | "lowpower" | "notdetected"
        o["selected"] = (bthomeSensors & m.bit) != 0;
        o["willSendPlain"] = (includedPlain & m.bit) != 0;
        o["willSendEnc"] = (includedEnc & m.bit) != 0;
    }
    doc["bthomeBudgetMax"] = BTHOME_MAX_SERVICE_DATA;
}

uint32_t bthomeApplySelectionJson(JsonObjectConst sel, uint32_t current) {
    for (size_t i = 0; i < BTHOME_MEASUREMENT_COUNT; ++i) {
        const BTHomeMeasurementDef &m = BTHOME_MEASUREMENTS[i];
        if (sel[m.key].is<bool>()) {
            if (sel[m.key].as<bool>()) {
                current |= m.bit;
            } else {
                current &= ~m.bit;
            }
        }
    }
    return current;
}

std::string buildBTHomeMeasurements(bool incrementPacketId, bool includePacketId = true) {
    std::string payload;
    if (!activeBTHome || !isValidBTHomeMeasurement()) {
        return payload;
    }

    if (includePacketId && incrementPacketId) {
        ++bthomePacketId;
    }

    uint32_t included = bthomeFitMask(bthomeEncryption, includePacketId);

    payload.reserve(BTHOME_MAX_SERVICE_DATA);
    if (includePacketId) {
        appendBTHomeUInt8(payload, 0x00);
        appendBTHomeUInt8(payload, bthomePacketId);
    }
    // Emit in ascending object-id order (table order) as BTHome receivers expect.
    for (size_t i = 0; i < BTHOME_MEASUREMENT_COUNT; ++i) {
        const BTHomeMeasurementDef &m = BTHOME_MEASUREMENTS[i];
        if (included & m.bit) {
            appendBTHomeMeasurement(payload, m.bit);
        }
    }

    return payload;
}

std::string buildBTHomeServiceData(bool incrementPacketId) {
    std::string measurements = buildBTHomeMeasurements(incrementPacketId, !bthomeEncryption);
    if (measurements.empty()) {
        return measurements;
    }

    if (bthomeEncryption) {
        std::string encryptedPayload;
        if (encryptBTHomePayload(measurements, encryptedPayload)) {
            return encryptedPayload;
        }
        return std::string();
    }

    std::string payload;
    payload.reserve(1 + measurements.length());
    appendBTHomeUInt8(payload, BTHOME_DEVICE_INFO);
    payload += measurements;
    return payload;
}

void invalidateBTHomeServiceDataCache() {
    bthomeCachedServiceData.clear();
    bthomeCachedServiceDataValid = false;
}

bool clearBTHomeAdvertisementData();

bool updateBTHomeAdvertisementData(bool incrementPacketId, bool forcePrimaryAdvertisement = false, bool rebuildPayload = true) {
    if (!activeBTHome) {
        invalidateBTHomeServiceDataCache();
        return false;
    }

    if (!isValidBTHomeMeasurement()) {
        clearBTHomeAdvertisementData();
        Serial.println("-->[BLE ] BTHome payload skipped: no valid selected measurement. CO2: " + String(co2) + " ppm, Temp: " + String(temp) + " C, Hum: " + String(hum) + " %");
        return false;
    }

    if (rebuildPayload || !bthomeCachedServiceDataValid) {
        bthomeCachedServiceData = buildBTHomeServiceData(incrementPacketId);
        bthomeCachedServiceDataValid = !bthomeCachedServiceData.empty();
    }

    if (!bthomeCachedServiceDataValid) {
        clearBTHomeAdvertisementData();
        Serial.println("-->[BLE ] BTHome payload skipped: service data is empty.");
        return false;
    }

    NimBLEAdvertisementData advertisementData;
    advertisementData.setServiceData(NimBLEUUID(static_cast<uint16_t>(BTHOME_UUID)), bthomeCachedServiceData);

    NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
    if (activeBLE && sensirionBLEInitialized && !forcePrimaryAdvertisement) {
        advertising->enableScanResponse(true);
        bool updated = advertising->setScanResponseData(advertisementData);
        updated = advertising->refreshAdvertisingData() && updated;
        if (!advertising->isAdvertising()) {
            updated = advertising->start() && updated;
        }
        if (!updated) {
            Serial.println("-->[BLE ] BTHome scan response update failed.");
            return false;
        }
    } else {
        advertisementData.setFlags(0x06);
        advertising->enableScanResponse(false);
        advertising->setAdvertisingInterval(BTHOME_ADV_INTERVAL);
        advertising->stop();
        bool updated = advertising->setAdvertisementData(advertisementData);
        updated = advertising->start() && updated;
        if (!updated) {
            Serial.println("-->[BLE ] BTHome advertisement update failed.");
            return false;
        }
    }

#ifdef DEBUG_BLE
    String bthomeDebug = "-->[BLE ] BTHome CO2: " + String(co2) + " ppm, Temp: " + String(temp) + " C, Hum: " + String(hum) + " %, Battery: " + String(getBTHomeBatteryLevel()) + "%, Voltage: " + String(batteryVoltage, 2) + " V";
    if (hasParticleSensor()) {
        bthomeDebug += ", PM2.5: " + String(pm25) + " ug/m3, PM10: " + String(pm10) + " ug/m3";
    }
    bthomeDebug += ", Encrypted: " + String(bthomeEncryption ? "yes" : "no");
    Serial.println(bthomeDebug);
#endif
    return true;
}

bool restoreSensirionAdvertisementData() {
    if (!sensirionBLEInitialized) {
        return false;
    }

    if (!writeSensirionCurrentSample()) {
        return false;
    }
    NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
    NimBLEAdvertisementData emptyScanResponse;
    advertising->stop();
    advertising->setScanResponseData(emptyScanResponse);
    advertising->enableScanResponse(false);
    provider.commitSample();
    return true;
}

bool clearBTHomeAdvertisementData() {
    invalidateBTHomeServiceDataCache();
    if (!bleInitialized) {
        return true;
    }

    NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
    if (sensirionBLEInitialized) {
        NimBLEAdvertisementData emptyScanResponse;
        advertising->setScanResponseData(emptyScanResponse);
        advertising->enableScanResponse(false);
        return advertising->refreshAdvertisingData();
    }

    advertising->stop();
    return true;
}

void ensureBTHomeAdvertisingActive() {
    static uint32_t lastAttemptMs = 0;
    static bool attempted = false;
    if (!activeBTHome || !bleInitialized || sensorDataLost) {
        attempted = false;
        return;
    }

    NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
    if (advertising->isAdvertising()) {
        attempted = false;
        return;
    }

    const bool recoverSensirion = activeBLE && sensirionBLEInitialized;
    const bool validBTHome = isValidBTHomeMeasurement();
    if (!recoverSensirion && !validBTHome) {
        attempted = false;
        return;
    }

    const uint32_t nowMs = millis();
    if (attempted && uint32_t(nowMs - lastAttemptMs) < 1000) return;
    attempted = true;
    lastAttemptMs = nowMs;

    Serial.println("-->[BLE ] Advertising was stopped; restarting.");
    if (recoverSensirion) advertising->start();
    if (validBTHome) updateBTHomeAdvertisementData(false);
}

#endif  // SUPPORT_BLE && SUPPORT_BTHOME_BLE
#endif  // CO2_Gadget_BTHome_h
