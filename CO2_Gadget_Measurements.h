// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_Measurements_h
#define CO2_Gadget_Measurements_h

// Measurements that can be shown, and which ones are the main and the secondary values.
// Independent of the display type, so that every display and the web can show the same.

bool isMeasurementAvailable(uint8_t measurement) {
    switch (measurement) {
        case MEASUREMENT_CO2:
        case MEASUREMENT_TEMPERATURE:
        case MEASUREMENT_HUMIDITY:
            return true;
        case MEASUREMENT_PM25:
            return sensors.isUnitRegistered(UNIT::PM25);
        default:
            return false;
    }
}

// Value without units, or an empty string when there is no reading yet
String getMeasurementText(uint8_t measurement) {
    bool noClimate = (temp == 0) && (hum == 0);
    switch (measurement) {
        case MEASUREMENT_CO2:
            return ((co2 == 0) || (co2 > 9999)) ? String() : String(co2);
        case MEASUREMENT_TEMPERATURE: {
            float value = showFahrenheit ? tempFahrenheit : temp;
            return noClimate ? String() : String(value, (fabsf(value) < 99.95f) ? 1 : 0);
        }
        case MEASUREMENT_HUMIDITY:
            return noClimate ? String() : String((int)lroundf(hum));  // String(hum, 0) adds a space before a single digit
        case MEASUREMENT_PM25:
            return areParticlesValid() ? String(pm25) : String();
        default:
            return String();
    }
}

struct ShownMeasurements {
    uint8_t main;
    uint8_t secondary[DISPLAY_SECONDARY_VALUES];  // Left, center and right
};

// Applies the "Auto" settings. With them, and without a particle sensor, the result is CO2 as main
// value, temperature on the left and humidity on the right.
ShownMeasurements getShownMeasurements() {
    static const uint8_t autoOrder[DISPLAY_SECONDARY_VALUES][3] = {
        {MEASUREMENT_TEMPERATURE, MEASUREMENT_CO2, MEASUREMENT_HUMIDITY},
        {MEASUREMENT_PM25, MEASUREMENT_CO2, MEASUREMENT_NONE},
        {MEASUREMENT_HUMIDITY, MEASUREMENT_CO2, MEASUREMENT_TEMPERATURE}};
    ShownMeasurements shown;
    shown.main = displayMainValue;
    if (!isMeasurementAvailable(shown.main)) {
        bool onlyParticles = isMeasurementAvailable(MEASUREMENT_PM25) && !sensors.isUnitRegistered(UNIT::CO2);
        shown.main = onlyParticles ? MEASUREMENT_PM25 : MEASUREMENT_CO2;
    }

    uint8_t used = 1 << shown.main;  // One bit for each measurement already on the screen
    for (uint8_t i = 0; i < DISPLAY_SECONDARY_VALUES; i++) used |= 1 << displaySecondaryValues[i];
    for (uint8_t i = 0; i < DISPLAY_SECONDARY_VALUES; i++) {
        uint8_t choice = displaySecondaryValues[i];
        if (choice == MEASUREMENT_AUTO) {
            for (uint8_t candidate : autoOrder[i]) {
                choice = candidate;
                if (!(used & (1 << candidate))) break;
                choice = MEASUREMENT_NONE;
            }
            used |= 1 << choice;
            // "Show temperature" and "Show humidity" hide the automatic values and leave their place empty
            if ((choice == MEASUREMENT_TEMPERATURE && !displayShowTemperature) || (choice == MEASUREMENT_HUMIDITY && !displayShowHumidity)) choice = MEASUREMENT_NONE;
        }
        shown.secondary[i] = isMeasurementAvailable(choice) ? choice : (uint8_t)MEASUREMENT_NONE;
    }
    return shown;
}

#endif  // CO2_Gadget_Measurements_h
