// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_ScreenStore_h
#define CO2_Gadget_ScreenStore_h

// The screens installed from JSON files, and the texts of the items. The same for every display, whose file defines
// before this one: SCREEN_W and SCREEN_H, its size in pixels, and SCREEN_MIN_FREE_HEAP, the memory not to use.

// An item of a measurement that the device does not have is not drawn
bool isItemHidden(const ScreenItem &item) {
    return (item.source != MEASUREMENT_NONE) && !isMeasurementAvailable(item.source);
}

const char *getUnitsText(uint8_t measurement) {
    switch (measurement) {
        case MEASUREMENT_CO2:
            return "ppm";
        case MEASUREMENT_TEMPERATURE:
            return showFahrenheit ? "°F" : "°C";
        case MEASUREMENT_HUMIDITY:
            return "%";
        default:
            return "ug/m3";
    }
}

String getItemText(const ScreenItem &item, const char *texts) {
    if (item.type == ITEM_UNITS) return getUnitsText(item.source);
    String text = texts + item.x2;
    if (item.type == ITEM_VALUE) {
        const uint16_t stat = (item.stat == STAT_NONE) ? HISTORY_GAP : getHistoryStat(item.source, item.stat, item.hours);
        const String value = (item.stat == STAT_NONE) ? getMeasurementText(item.source) : (stat == HISTORY_GAP) ? String() : String(stat);
        text += value.length() ? value.c_str() : "--";
        if (item.units) text += (item.stat == STAT_PERIOD) ? " h" : getUnitsText(item.source);
    }
    return text;
}

#ifdef SUPPORT_SCREEN_FILES
ScreenFile *screenFile = nullptr;            // The one of screenFileOwner, or null to use the built-in screen
uint8_t screenFileOwner = SCREEN_NONE;       // Screen whose file was looked for the last time
uint32_t screenFileRetryMillis = 0;          // When there was not enough memory to read it, or 0

volatile bool screenFilesChanged = false;    // Set by the web server when a file is installed or deleted
char installedScreenNames[USER_SCREENS][SCREEN_SHORT_NAME_SIZE] = {"Own 1", "Own 2", "Own 3", "Own 4", "Own 5", "Own 6", "Own 7", "Own 8"};  // For the menu
RTC_NOINIT_ATTR KeptScreens keptScreens;
bool useScreenFiles = false;                 // Since a start or a change of the files. If not, after a deep sleep, keptScreens

// While a file is being replaced, the new one has another name (CO2_Gadget_ScreenUpload.h)
String getScreenFilePath(uint8_t screenId, bool isNew) {
    return String("/screens/") + getScreenKey(screenId) + (isNew ? ".new" : ".json");
}

// Reads and checks a file. Returns nullptr and the screen, to be freed by the caller, or what is wrong (see parseScreenFile)
const char *readScreenFile(const String &path, ScreenFile *&screen, int &wrongItem) {
    const char *error = "file size";
    screen = nullptr;
    wrongItem = -1;
    File file = SPIFFS.open(path);
    const size_t size = file ? file.size() : 0;
    if ((size > 0) && (size <= SCREEN_FILE_MAX_SIZE)) {
        error = screenFileNoMemory;
        // The JSON in memory needs several times its size
        if (ESP.getFreeHeap() > SCREEN_MIN_FREE_HEAP + sizeof(ScreenFile) + size * 3) screen = (ScreenFile *)calloc(1, sizeof(ScreenFile));
        if (screen != nullptr) {
            String json;
            json.reserve(size);
            while (file.available()) json += (char)file.read();  // readString() waits one second at the end
            error = parseScreenFile(json, SCREEN_W, SCREEN_H, *screen, wrongItem);
        }
    }
    file.close();
    if (error != nullptr) {
        free(screen);
        screen = nullptr;
    }
    return error;
}

bool isScreenInstalled(uint8_t screenId) {
    return SPIFFS.exists(getScreenFilePath(screenId, false)) || SPIFFS.exists(getScreenFilePath(screenId, true));
}

// Keeps what the choice of the screen needs to know of a file. Without a screen, it is missing or not valid
void setInstalledScreen(uint8_t screenId, const ScreenFile *screen) {
    const uint8_t bit = 1 << (screenId - BUILT_IN_SCREENS);
    bool hasCO2 = false;
    for (uint8_t i = 0; screen && (i < screen->screen.itemCount); i++) {
        const ScreenItem &item = screen->items[i];
        if ((item.source == MEASUREMENT_CO2) && ((item.type == ITEM_CHART) || ((item.type == ITEM_VALUE) && (item.stat == STAT_NONE)))) hasCO2 = true;
    }
    char *name = installedScreenNames[screenId - BUILT_IN_SCREENS];
    if (screen) {
        memcpy(name, screen->name, SCREEN_SHORT_NAME_SIZE);
    } else {
        snprintf(name, SCREEN_SHORT_NAME_SIZE, "Own %d", screenId - BUILT_IN_SCREENS + 1);
    }
    installedScreensWithCO2 = hasCO2 ? (installedScreensWithCO2 | bit) : (installedScreensWithCO2 & ~bit);
    installedScreens = screen ? (installedScreens | bit) : (installedScreens & ~bit);
}

// Checks all the files, at the start
void findInstalledScreens() {
    useScreenFiles = true;
    if (!SPIFFS.begin()) return;
    for (uint8_t i = BUILT_IN_SCREENS; i < DISPLAY_SCREENS; i++) {
        if (!isScreenInstalled(i)) continue;
        String path = getScreenFilePath(i, true);
        if (!SPIFFS.exists(path)) path = getScreenFilePath(i, false);
        ScreenFile *screen = nullptr;
        int wrongItem;
        const char *error = readScreenFile(path, screen, wrongItem);
        setInstalledScreen(i, screen);
        free(screen);
        if (error != nullptr) Serial.printf("-->[SCRN] Screen file %s not used. Wrong: %s%s\n", path.c_str(), error, (wrongItem >= 0) ? (" in item " + String(wrongItem + 1)).c_str() : "");
    }
}

uint32_t getScreenListChecksum() {
    return esp_rom_crc32_le(displayNormalScreen, (const uint8_t *)screenList, sizeof(screenList)) | 1;
}

// Before a deep sleep: keeps the installed screens for the next wakes, only if something changed
void keepScreens() {
    if (!useScreenFiles && !screenFilesChanged && keptScreens.isValid() && (keptScreens.listChecksum == getScreenListChecksum())) return;
    keptScreens.used = keptScreens.installed = keptScreens.withCO2 = 0;
    keptScreens.listChecksum = getScreenListChecksum();
    // If they do not all fit, first the normal one, then the shown ones in their order, and the hidden ones at the end
    for (uint8_t step = 0; SPIFFS.begin() && (step < 3); step++) {
        for (const ScreenUse &use : screenList) {
            const uint8_t useStep = (use.id == displayNormalScreen) ? 0 : (use.seconds != SCREEN_HIDDEN) ? 1 : 2;
            if ((use.id < BUILT_IN_SCREENS) || (useStep != step) || !isScreenInstalled(use.id)) continue;
            String path = getScreenFilePath(use.id, true);
            if (!SPIFFS.exists(path)) path = getScreenFilePath(use.id, false);
            ScreenFile *screen = nullptr;
            int wrongItem;
            const char *error = readScreenFile(path, screen, wrongItem);
            if (error == screenFileNoMemory) keptScreens.listChecksum = 0;  // Try again before the next sleep
            if (screen == nullptr) continue;
            const uint8_t bit = 1 << (use.id - BUILT_IN_SCREENS);
            setInstalledScreen(use.id, screen);
            if (keptScreens.add(use.id, *screen)) {
                keptScreens.installed |= bit;
                keptScreens.withCO2 |= installedScreensWithCO2 & bit;
            } else {
                Serial.printf("-->[SCRN] Screen file %s not kept for low power mode: no room\n", path.c_str());
            }
            free(screen);
        }
    }
    keptScreens.checksum = keptScreens.getChecksum();
}

// After a deep sleep. If something is wrong there are no installed screens, so the built-in ones are used
void restoreKeptScreens() {
    if (useScreenFiles) return;
    const bool isValid = keptScreens.isValid();
    installedScreens = isValid ? keptScreens.installed : 0;
    installedScreensWithCO2 = isValid ? keptScreens.withCO2 : 0;
    KeptScreen kept;
    size_t position = 0;
    while (isValid && keptScreens.read(position, kept)) {
        if ((kept.id >= BUILT_IN_SCREENS) && (kept.id < DISPLAY_SCREENS)) memcpy(installedScreenNames[kept.id - BUILT_IN_SCREENS], kept.name, SCREEN_SHORT_NAME_SIZE);
    }
}

ScreenFile *loadKeptScreen(uint8_t screenId) {
    if (!keptScreens.isValid()) return nullptr;
    ScreenFile *screen = (ScreenFile *)calloc(1, sizeof(ScreenFile));
    KeptScreen kept;
    size_t position = 0;
    while (screen && keptScreens.read(position, kept, screen)) {
        if (kept.id == screenId) return screen;
    }
    free(screen);
    return nullptr;
}

// The built-in screen with the chart. It uses the items of the files
ScreenFile *makeChartScreen() {
    static const char texts[] = "\0CO2 \0PM2.5 \0Min \0Max \0Avg ";
    enum { TEXT_CO2 = 1, TEXT_PM25 = 6, TEXT_MIN = 13, TEXT_MAX = 18, TEXT_AVERAGE = 23 };
    constexpr bool isTiny = (SCREEN_H < 100);
    constexpr int16_t margin = isTiny ? 0 : 2;
    constexpr int16_t textHeight = isTiny ? 11 : 19;
    constexpr int16_t bottomY = SCREEN_H - margin - textHeight;
    constexpr int16_t chartY = margin + textHeight + (isTiny ? 4 : 5);
    ScreenFile *file = (ESP.getFreeHeap() > SCREEN_MIN_FREE_HEAP + sizeof(ScreenFile)) ? (ScreenFile *)calloc(1, sizeof(ScreenFile)) : nullptr;
    if (file == nullptr) return nullptr;
    const uint8_t source = isOnlyParticles() ? MEASUREMENT_PM25 : MEASUREMENT_CO2;
    memcpy(file->texts, texts, sizeof(texts));
    uint8_t count = 0;
    const auto addValue = [&](int16_t x, int16_t y, uint8_t align, int16_t text, uint8_t stat) {
        ScreenItem &item = file->items[count++];
        item.type = ITEM_VALUE;
        item.x = x;
        item.y = y;
        item.x2 = text;
        item.stat = stat;
        item.source = source;
        item.align = align;
        item.autoColor = true;
        item.units = (stat == STAT_NONE) || (stat == STAT_PERIOD);
        item.hours = HISTORY_MAX_HOURS;
    };
    addValue(margin, margin, 0, isOnlyParticles() ? TEXT_PM25 : TEXT_CO2, STAT_NONE);
    addValue(SCREEN_W - margin, margin, 2, 0, STAT_PERIOD);
    addValue(margin, bottomY, 0, TEXT_MIN, STAT_MIN);
    if (SCREEN_W >= 290) addValue(SCREEN_W / 2, bottomY, 1, TEXT_AVERAGE, STAT_AVERAGE);
    addValue(SCREEN_W - margin, bottomY, 2, TEXT_MAX, STAT_MAX);
    ScreenItem &chart = file->items[count++];
    chart.type = ITEM_CHART;
    chart.y = chartY;
    chart.x2 = SCREEN_W - 1;
    chart.y2 = SCREEN_H - chartY;
    chart.source = source;
    chart.autoColor = chart.fill = true;
    chart.hours = HISTORY_MAX_HOURS;
    file->setTemplate(count, screenColors[SCREEN_BACKGROUND]);
    return file;
}

// Reads the file of an installed screen. Only one is in memory at a time
void loadScreenFile(uint8_t screenId) {
    if (!screenFilesChanged && (screenId == screenFileOwner) && ((screenFileRetryMillis == 0) || (millis() - screenFileRetryMillis < 10000))) return;
    if (screenFilesChanged) useScreenFiles = true;
    screenFilesChanged = false;
    screenFileRetryMillis = 0;
    free(screenFile);
    screenFile = nullptr;
    screenFileOwner = screenId;
    if ((screenId < BUILT_IN_SCREENS) && (screenId != SCREEN_CHART)) return;
    if (!useScreenFiles || (screenId == SCREEN_CHART)) {
        screenFile = (screenId == SCREEN_CHART) ? makeChartScreen() : loadKeptScreen(screenId);
        if (screenFile == nullptr) screenFileRetryMillis = millis() | 1;
        return;
    }
    if (!SPIFFS.begin()) return;
    String path = getScreenFilePath(screenId, true);
    if (!SPIFFS.exists(path)) path = getScreenFilePath(screenId, false);
    if (!SPIFFS.exists(path)) return;

    int wrongItem;
    const char *error = readScreenFile(path, screenFile, wrongItem);
    if (error == nullptr) {
        Serial.printf("-->[SCRN] Screen file %s: %d items\n", path.c_str(), screenFile->screen.itemCount);
        return;
    }
    if (error == screenFileNoMemory) screenFileRetryMillis = millis() | 1;
    Serial.printf("-->[SCRN] Screen file %s not used. Wrong: %s", path.c_str(), error);
    Serial.println((wrongItem >= 0) ? " in item " + String(wrongItem + 1) : String());
}
#endif  // SUPPORT_SCREEN_FILES
#endif  // CO2_Gadget_ScreenStore_h
