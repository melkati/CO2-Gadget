// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_Measurements_h
#define CO2_Gadget_Measurements_h

// Measurements that can be shown, and which ones are the main and the secondary values.
// Independent of the display type, so that every display and the web can show the same.

bool isMeasurementAvailable(uint8_t measurement) {
    switch (measurement) {
        case MEASUREMENT_CO2:
            return !isOnlyParticles();
        case MEASUREMENT_TEMPERATURE:
        case MEASUREMENT_HUMIDITY:
            return hasClimate();
        case MEASUREMENT_PM25:
            return hasParticleSensor();
        case MEASUREMENT_PM1:
            return hasPM1();
        case MEASUREMENT_PM4:
            return hasPM4();
        case MEASUREMENT_PM10:
            return hasPM10();
        default:
            return false;
    }
}

// False until the first reading (start, warm-up), and when the sensor stopped giving them
bool hasReading(uint8_t measurement) {
    switch (measurement) {
        case MEASUREMENT_CO2:
            return co2 != 0;
        case MEASUREMENT_TEMPERATURE:
        case MEASUREMENT_HUMIDITY:
            return (temp != 0) || (hum != 0);
        default:
            return areParticlesValid();
    }
}

// Value without units, or an empty string when there is no reading or it does not fit
String getMeasurementText(uint8_t measurement) {
    if (!hasReading(measurement)) return String();
    switch (measurement) {
        case MEASUREMENT_CO2:
            return (co2 > 9999) ? String() : String(co2);
        case MEASUREMENT_TEMPERATURE: {
            float value = showFahrenheit ? fahrenheitFrom(temp) : temp;
            return String(value, (fabsf(value) < 99.95f) ? 1 : 0);
        }
        case MEASUREMENT_HUMIDITY:
            return String((int)lroundf(hum));  // String(hum, 0) adds a space before a single digit
        case MEASUREMENT_PM25:
            return String(pm25);
        case MEASUREMENT_PM1:
            return String(pm1);
        case MEASUREMENT_PM4:
            return String(pm4);
        case MEASUREMENT_PM10:
            return String(pm10);
        default:
            return String();
    }
}

struct ShownMeasurements {
    uint8_t main;
    uint8_t secondary[DISPLAY_SECONDARY_VALUES];  // Left, center and right
};

bool isScreenAvailable(uint8_t screen) {
    switch (screen) {
        case SCREEN_CLIMATE:
            return hasClimate();
        case SCREEN_PARTICLES:
            return hasParticleSensor() && (deepSleepData.lowPowerMode == HIGH_PERFORMANCE);  // Not measured in low power mode
        case SCREEN_CHART:
#ifdef SUPPORT_SCREEN_FILES
            return true;
#else
            return false;
#endif
        default:
            if (screen < BUILT_IN_SCREENS) return true;
            // An installed one is always shown: the user chose what it has
            return (screen < DISPLAY_SCREENS) && (installedScreens & (1 << (screen - BUILT_IN_SCREENS)));
    }
}

uint8_t getScreenPosition(uint8_t screen) {
    for (uint8_t i = 0; i < DISPLAY_SCREENS; i++) {
        if (screenList[i].id == screen) return i;
    }
    return 0;
}

uint16_t getScreenSeconds(uint8_t screen) {
    return screenList[getScreenPosition(screen)].seconds;
}

bool isScreenShown(uint8_t screen) {
    return isScreenAvailable(screen) && (getScreenSeconds(screen) != SCREEN_HIDDEN);
}

bool isInCarousel(uint8_t screen) {
    return isScreenShown(screen) && (getScreenSeconds(screen) > 0);
}

bool isScreenWithCO2(uint8_t screen) {
    if (screen >= BUILT_IN_SCREENS) return installedScreensWithCO2 & (1 << (screen - BUILT_IN_SCREENS));
    return (screen == SCREEN_SUMMARY) || (screen == SCREEN_CHART) || ((screen == SCREEN_MAIN) && (displayMainValue <= MEASUREMENT_CO2));
}

// The screen to stay on while the CO2 is high: the normal one, or the first one of the list that has it
uint8_t getCO2Screen() {
    if (isScreenAvailable(displayNormalScreen) && isScreenWithCO2(displayNormalScreen)) return displayNormalScreen;
    for (const ScreenUse &use : screenList) {
        if (isScreenShown(use.id) && isScreenWithCO2(use.id)) return use.id;
    }
    return SCREEN_SUMMARY;
}

// The one that stays on the display or, with the carousel, the one of this moment
uint8_t getNormalScreen() {
    if (displayCarousel) {
        if (carouselHeld) return getCO2Screen();
        if (isInCarousel(carouselScreen)) return carouselScreen;
    }
    return isScreenAvailable(displayNormalScreen) ? displayNormalScreen : (uint8_t)SCREEN_MAIN;
}

uint8_t getCurrentScreen() {
    return isScreenAvailable(requestedScreen) ? requestedScreen : getNormalScreen();
}

// Goes to the next (1) or previous (-1) screen, skipping the hidden ones and those without their sensor
void changeScreen(int8_t step) {
    const uint8_t normal = getNormalScreen();
    const uint8_t current = getCurrentScreen();
    uint8_t screen = current;
    uint8_t position = getScreenPosition(current);
    do {
        position = (position + DISPLAY_SCREENS + step) % DISPLAY_SCREENS;
        screen = screenList[position].id;
    } while ((screen != current) && (screen != normal) && !isScreenShown(screen));
    if (screen == current) return;
    requestedScreen = (screen == normal) ? (uint8_t)SCREEN_NONE : screen;
    requestedScreenMillis = millis();
#ifndef SUPPORT_EINK  // It draws the new screen without being told, and this would be a full refresh
    shouldRedrawDisplay = true;
#endif
}

// Returns true when it is time to go back to the normal screen
bool endRequestedScreen() {
    if ((requestedScreen == SCREEN_NONE) || (displayReturnTime == 0) || (millis() - requestedScreenMillis < displayReturnTime * 1000UL)) return false;
    requestedScreen = SCREEN_NONE;
    return true;
}

// The image of an e-ink display stays during a deep sleep, so the time of its screen goes on. As a 32 bit counter:
// it can overflow, the differences are right
uint32_t getCarouselMillis() {
#ifdef SUPPORT_EINK
    return (uint32_t)getReliableUptimeSeconds() * 1000UL;
#else
    return millis();
#endif
}

// Moves the carousel when it is time. Returns true if the display must change
bool updateCarousel() {
    if (!displayCarousel) {
        carouselMillis = getCarouselMillis();
        return false;
    }
    const uint8_t before = getCurrentScreen();
#ifdef SUPPORT_EINK
    const bool isPaused = false;  // It never turns off
    const bool isEachWake = false;
#else
    const bool isEachWake = (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER);  // Draws only once: a screen on each wake
    const bool isPaused = (actualDisplayBrightness == 0) && !isEachWake;
#endif
    carouselHeld = carouselStayOnCO2 && (co2 > co2RedRange - (carouselHeld ? PIN_HYSTERESIS : 0));
    if (carouselHeld || (requestedScreen != SCREEN_NONE) || isPaused) {
        carouselMillis = getCarouselMillis();
    } else if (isEachWake || !isInCarousel(carouselScreen) || (getCarouselMillis() - carouselMillis >= getScreenSeconds(carouselScreen) * 1000UL)) {
        carouselMillis = getCarouselMillis();
        const uint8_t position = getScreenPosition(carouselScreen);
        for (uint8_t i = 1; i < DISPLAY_SCREENS; i++) {
            const uint8_t screen = screenList[(position + i) % DISPLAY_SCREENS].id;
            if (isInCarousel(screen)) {
                carouselScreen = screen;
                break;
            }
        }
    }
    return getCurrentScreen() != before;
}

// Applies the "Auto" settings. With them, and without a particle sensor, the result is CO2 as main
// value, temperature on the left and humidity on the right.
ShownMeasurements getShownMeasurements() {
    static const uint8_t autoOrder[DISPLAY_SECONDARY_VALUES][3] = {
        {MEASUREMENT_TEMPERATURE, MEASUREMENT_CO2, MEASUREMENT_HUMIDITY},
        {MEASUREMENT_PM25, MEASUREMENT_CO2, MEASUREMENT_NONE},
        {MEASUREMENT_HUMIDITY, MEASUREMENT_CO2, MEASUREMENT_TEMPERATURE}};
    ShownMeasurements shown;
    shown.main = displayMainValue;
    if (!isMeasurementAvailable(shown.main)) shown.main = isOnlyParticles() ? MEASUREMENT_PM25 : MEASUREMENT_CO2;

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

// For the web: the values chosen for the main screen, by their names in the live data and with the main
// one first. Left out with the default settings, so that the web uses its own default layout.
void addShownMeasurements(JsonDocument &doc) {
    bool isDefault = (displayMainValue == MEASUREMENT_AUTO) && displayShowTemperature && displayShowHumidity;
    for (uint8_t choice : displaySecondaryValues) isDefault = isDefault && (choice == MEASUREMENT_AUTO);
    if (isDefault) return;

    static const char *const names[] = {"", "co2", "temp", "hum", "pm25"};  // In the order of Measurement
    const ShownMeasurements shown = getShownMeasurements();
    JsonArray values = doc["shown"].to<JsonArray>();
    values.add(names[shown.main]);
    for (uint8_t secondary : shown.secondary) {
        if (secondary != MEASUREMENT_NONE) values.add(names[secondary]);
    }
}

// The main screen shows the values chosen by the user, the others always the same ones
ShownMeasurements getScreenMeasurements(uint8_t screen) {
    ShownMeasurements shown;
    switch (screen) {
        case SCREEN_CLIMATE:
            shown = {MEASUREMENT_TEMPERATURE, {MEASUREMENT_CO2, MEASUREMENT_NONE, MEASUREMENT_HUMIDITY}};
            break;
        case SCREEN_PARTICLES:
            shown = {MEASUREMENT_PM25, {MEASUREMENT_TEMPERATURE, MEASUREMENT_CO2, MEASUREMENT_HUMIDITY}};
            break;
        default:
            return getShownMeasurements();
    }
    for (uint8_t &secondary : shown.secondary) {
        if (!isMeasurementAvailable(secondary)) secondary = MEASUREMENT_NONE;
    }
    return shown;
}

#endif  // CO2_Gadget_Measurements_h
