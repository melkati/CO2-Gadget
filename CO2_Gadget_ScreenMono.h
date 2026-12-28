// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_ScreenMono_h
#define CO2_Gadget_ScreenMono_h

// Draws the screens on displays of one color. The whole image is drawn each time, so nothing is kept of the last one.
//
// The file of each display defines before this one, with the positions in pixels from the top left corner:
//   void drawMonoRect(int16_t x, int16_t y, int16_t width, int16_t height, uint8_t radius, bool fill, MonoColor color)
//   void drawMonoLine(int16_t x, int16_t y, int16_t x2, int16_t y2, MonoColor color)
//   void drawMonoText(int16_t x, int16_t y, const String &text, uint8_t font, MonoColor color)  // Without FONT_ROLE_BIG
//   void drawMonoDigit(int16_t x, int16_t y, char digit, MonoColor color)  // With FONT_ROLE_BIG
//   int16_t getMonoTextWidth(const String &text, uint8_t font)  // Without FONT_ROLE_BIG
//   void drawMonoIcon(int16_t x, int16_t y, uint8_t measurement, MonoColor color)  // Of 16 x 16
//   void drawMonoBattery(int16_t x, int16_t y, MonoColor color)
//   void drawMonoStatusIcons(int16_t x, int16_t y, MonoColor color)
//   const uint8_t monoFontAscent[], monoFontHeight[]  // By ScreenFont. The digits go from the top to the ascent
//   MONO_BIG_DIGIT_WIDTH, with the space between digits
// and the built-in screens: monoClimateScreen, monoParticlesScreen and monoSummaryScreen

#define MONO_ICON_WIDTH 18  // With the space before the text
#define PM25_RED 37         // In µg/m³, as in getPM25Color()

// A high value is drawn inverted, as there is no red. Same limits as on the color displays
bool isMeasurementHigh(uint8_t measurement) {
    if (!hasReading(measurement)) return false;
    if (measurement == MEASUREMENT_CO2) return co2 >= co2RedRange;
    return (measurement == MEASUREMENT_PM25) && (pm25 > PM25_RED);
}

// As isMeasurementHigh(), with the number of the item if it is a statistic
bool isItemHigh(const ScreenItem &item) {
    if ((item.type != ITEM_VALUE) || (item.stat == STAT_NONE)) return isMeasurementHigh(item.source);
    const uint16_t value = (item.stat == STAT_PERIOD) ? HISTORY_GAP : getHistoryStat(item.source, item.stat, item.hours);
    if (value == HISTORY_GAP) return false;
    return (item.source == MEASUREMENT_CO2) ? (value >= co2RedRange) : (value > PM25_RED);
}

MonoColor getOppositeColor(MonoColor color) {
    return (color == MONO_BLACK) ? MONO_WHITE : MONO_BLACK;
}

// Lines and rectangles with the automatic color of a measurement are a warning: only drawn while it is high
bool isMonoItemHidden(const ScreenItem &item) {
    if (isItemHidden(item)) return true;
    return ((item.type == ITEM_LINE) || (item.type == ITEM_RECT)) && item.autoColor && (item.source != MEASUREMENT_NONE) && !isMeasurementHigh(item.source);
}

// What is below an item: the last filled rectangle that contains its x, y, or the background. isWarning: the
// rectangle is already the warning of the measurement of the item
MonoColor getMonoBackground(const ScreenTemplate &screen, uint8_t index, bool &isWarning) {
    const ScreenItem &item = screen.items[index];
    isWarning = false;
    while (index-- > 0) {
        const ScreenItem &below = screen.items[index];
        if ((below.type != ITEM_RECT) || !below.fill || isMonoItemHidden(below) || (item.x < below.x) || (item.x > below.x2 + 1) || (item.y < below.y) || (item.y > below.y2)) continue;
        if (!below.autoColor) return below.color ? MONO_WHITE : MONO_BLACK;
        bool ignored;
        isWarning = (below.source != MEASUREMENT_NONE) && (below.source == item.source);
        return getOppositeColor(getMonoBackground(screen, index, ignored));
    }
    return screen.background ? MONO_WHITE : MONO_BLACK;
}

// The big font only has digits. The others are rectangles
int16_t getMonoBigWidth(char character) {
    return (character == '.') ? MONO_BIG_DIGIT_WIDTH / 3 : (character == '-') ? MONO_BIG_DIGIT_WIDTH / 2 : MONO_BIG_DIGIT_WIDTH;
}

void drawMonoBigText(int16_t x, int16_t y, const String &text, MonoColor color) {
    const int16_t height = monoFontAscent[FONT_ROLE_BIG];
    const int16_t thickness = max(2, height / 7);
    for (const char character : text) {
        const int16_t width = getMonoBigWidth(character);
        if (character == '.') {
            drawMonoRect(x + (width - thickness) / 2, y + height - thickness, thickness, thickness, 0, true, color);
        } else if (character == '-') {
            drawMonoRect(x + width / 8, y + (height - thickness) / 2, width * 3 / 4, thickness, 0, true, color);
        } else {
            drawMonoDigit(x, y, character, color);
        }
        x += width;
    }
}

void drawMonoTextItem(const ScreenItem &item, const char *texts, MonoColor background, bool isInWarning) {
    const String text = (item.type == ITEM_BATTERY_VOLTAGE) ? String(batteryVoltage, 1) + "V" : getItemText(item, texts);
    const bool isBig = (item.font == FONT_ROLE_BIG);
    const int16_t iconWidth = ((item.type == ITEM_VALUE) && item.icon) ? MONO_ICON_WIDTH : 0;
    int16_t width = iconWidth;
    if (isBig) {
        for (const char character : text) width += getMonoBigWidth(character);
    } else {
        width += getMonoTextWidth(text, item.font);
    }
    int16_t x = item.x - width * item.align / 2;
    MonoColor color = item.autoColor ? getOppositeColor(background) : item.color ? MONO_WHITE : MONO_BLACK;
    if (item.autoColor && !isInWarning && (item.source != MEASUREMENT_NONE) && isItemHigh(item)) {
        const int16_t margin = isBig ? MONO_BIG_MARGIN : 2;
        drawMonoRect(x - margin, item.y - margin, width + margin * 2, monoFontHeight[item.font] + margin * 2, margin, true, color);
        color = background;
    }
    if (iconWidth > 0) drawMonoIcon(x, item.y + monoFontAscent[item.font] / 2 - 8, item.source, color);
    x += iconWidth;
    if (isBig) {
        drawMonoBigText(x, item.y, text, color);
    } else {
        drawMonoText(x, item.y, text, item.font, color);
    }
}

// All the measurements in two columns, down to the bottom of the screen
void drawMonoSummary(int16_t top, MonoColor background) {
    static const char texts[] = "\0PM1 \0PM2.5 \0PM4 \0PM10 ";
    static const struct {
        uint8_t measurement;
        uint8_t text;  // Position in texts
    } rows[] = {{MEASUREMENT_CO2, 0}, {MEASUREMENT_TEMPERATURE, 0}, {MEASUREMENT_HUMIDITY, 0}, {MEASUREMENT_PM1, 1}, {MEASUREMENT_PM25, 6}, {MEASUREMENT_PM4, 13}, {MEASUREMENT_PM10, 18}};
    const bool hasParticles = isScreenAvailable(SCREEN_PARTICLES);
    const int16_t rowHeight = (SCREEN_H - top) / 4;
    top += (rowHeight - monoFontHeight[FONT_ROLE_SMALL]) / 2;
    int16_t y[2] = {top, top};
    for (const auto &row : rows) {
        const bool isParticles = (row.text != 0);
        if (!isMeasurementAvailable(row.measurement) || (isParticles && !hasParticles)) continue;
        ScreenItem item = {};
        item.type = ITEM_VALUE;
        item.source = row.measurement;
        item.x = isParticles ? SCREEN_W / 2 + 2 : 2;
        item.y = y[isParticles];
        item.x2 = row.text;
        item.autoColor = 1;
        item.units = !isParticles;
        item.icon = (row.measurement == MEASUREMENT_TEMPERATURE) || (row.measurement == MEASUREMENT_HUMIDITY);
        drawMonoTextItem(item, texts, background, false);
        y[isParticles] += rowHeight;
    }
}

uint32_t monoChartId = 0;  // History of the last chart drawn

// The limits are dotted lines, also seen on the filled part
void drawMonoChart(const ScreenItem &item, MonoColor color) {
    const HistoryChart chart(item.source, item.hours, item.x2 - item.x + 1, item.y2 - item.y + 1);
    uint16_t limits[2];
    getHistoryLimits(item.source, limits[0], limits[1]);
    uint16_t previous = 0;
    for (uint16_t column = 0; column < chart.columns; column++) {
        const int16_t x = item.x + column;
        uint16_t first, end;
        previous = chart.getRows(chart.getValue(column), previous, item.fill, first, end);
        if (end > first) drawMonoLine(x, item.y2 + 1 - end, x, item.y2 - first, color);
        if (column % 4 != 0) continue;
        for (uint16_t limit : limits) {
            if ((limit <= chart.bottom) || (limit >= chart.top)) continue;
            const uint16_t row = chart.getHeight(limit) - 1;
            const bool isCovered = (row >= first) && (row < end);
            if (isCovered && !item.fill) continue;
            drawMonoLine(x, item.y2 - row, x, item.y2 - row, isCovered ? getOppositeColor(color) : color);
        }
    }
    monoChartId = getHistoryId();
}

// The chart moves although the measurements do not change
bool isMonoChartOld(uint8_t screenId) {
#ifdef SUPPORT_SCREEN_FILES
    if ((screenFile == nullptr) || (screenId != screenFileOwner) || (monoChartId == getHistoryId())) return false;
    for (uint8_t i = 0; i < screenFile->screen.itemCount; i++) {
        if (screenFile->items[i].type == ITEM_CHART) return true;
    }
#endif
    return false;
}

void drawMonoScreen(const ScreenTemplate &screen) {
    drawMonoRect(0, 0, SCREEN_W, SCREEN_H, 0, true, screen.background ? MONO_WHITE : MONO_BLACK);
    for (uint8_t i = 0; i < screen.itemCount; i++) {
        const ScreenItem &item = screen.items[i];
        if (isMonoItemHidden(item)) continue;
        bool isInWarning;
        const MonoColor background = getMonoBackground(screen, i, isInWarning);
        const MonoColor color = item.autoColor ? getOppositeColor(background) : item.color ? MONO_WHITE : MONO_BLACK;
        switch (item.type) {
            case ITEM_STATUS_ICONS:
                drawMonoStatusIcons(item.x, item.y, color);
                break;
            case ITEM_BATTERY_ICON:
                if (displayShowBattery && (batteryVoltage >= 1)) drawMonoBattery(item.x, item.y, color);
                break;
            case ITEM_BATTERY_VOLTAGE:
                if (!displayShowBattery || !displayShowBatteryVoltage || (batteryVoltage < 1)) break;
                // Continues below
            case ITEM_VALUE:
            case ITEM_UNITS:
            case ITEM_TEXT:
                drawMonoTextItem(item, screen.texts, background, isInWarning);
                break;
            case ITEM_LINE:
                drawMonoLine(item.x, item.y, item.x2, item.y2, color);
                break;
            case ITEM_RECT:
                drawMonoRect(item.x, item.y, item.x2 - item.x + 1, item.y2 - item.y + 1, item.radius, item.fill, color);
                break;
            case ITEM_CHART:
                drawMonoChart(item, color);
                break;
            case ITEM_SUMMARY:
                drawMonoSummary(item.y, background);
                break;
            default:
                break;
        }
    }
}

// The current screen. The main one only shows the CO2: without its sensor, the particles
uint8_t getMonoScreen() {
    const uint8_t screen = getCurrentScreen();
    return ((screen == SCREEN_MAIN) && !isMeasurementAvailable(MEASUREMENT_CO2) && isScreenAvailable(SCREEN_PARTICLES)) ? (uint8_t)SCREEN_PARTICLES : screen;
}

// Any screen but the main one, which each display draws in its own way. Returns false if there is nothing to draw
bool drawMonoScreen(uint8_t screenId) {
#ifdef SUPPORT_SCREEN_FILES
    loadScreenFile(screenId);
    if (screenFile != nullptr) {
        drawMonoScreen(screenFile->screen);
        return true;
    }
#endif
    if (screenId == SCREEN_CLIMATE) {
        drawMonoScreen(monoClimateScreen);
    } else if (screenId == SCREEN_PARTICLES) {
        drawMonoScreen(monoParticlesScreen);
    } else if (screenId == SCREEN_SUMMARY) {
        drawMonoScreen(monoSummaryScreen);
    } else {
        return false;
    }
    return true;
}

#endif  // CO2_Gadget_ScreenMono_h
