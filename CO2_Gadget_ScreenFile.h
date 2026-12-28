// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_ScreenFile_h
#define CO2_Gadget_ScreenFile_h

// Items of a screen, and screens defined in JSON files. The format is documented in docs/screens.md.
// Nothing here depends on the type of display.

// A screen is a list of items. Each item says what to draw and where
enum ScreenItemType : uint8_t {
    // Built-in screens
    ITEM_MAIN_VALUE,        // x, y: right end and bottom of the digits
    ITEM_MAIN_UNITS,        // x, y: top left corner
    ITEM_SECONDARY_LEFT,    // x, y: top left corner
    ITEM_SECONDARY_CENTER,  // y: top. Centered in the space between left and right
    ITEM_SECONDARY_RIGHT,   // x, y: top right corner
    ITEM_SUMMARY,           // y: top. All the measurements, in two columns down to the bottom of the screen
    // Built-in screens and files. Same order as screenItemNames
    ITEM_STATUS_ICONS,     // x, y: top left corner of the strip
    ITEM_BATTERY_ICON,     // x, y: top left corner
    ITEM_BATTERY_VOLTAGE,  // x, y: top left corner
    // Files. x, y: top of the text, and its left end, center or right end (align)
    ITEM_VALUE,
    ITEM_UNITS,
    ITEM_TEXT,
    ITEM_LINE,  // From x, y to x2, y2
    ITEM_RECT,  // Top left corner in x, y and bottom right corner in x2, y2
    ITEM_CHART  // Of the history of source. Corners as in ITEM_RECT
};

enum ScreenFont : uint8_t { FONT_ROLE_SMALL,
                            FONT_ROLE_BIG,
                            FONT_ROLE_MINI };

struct ScreenItem {
    ScreenItemType type;
    int16_t x;
    int16_t y;
    int16_t x2;  // Position in ScreenTemplate::texts of the text of ITEM_TEXT or the label of ITEM_VALUE
    union {
        int16_t y2;
        int16_t stat;  // ITEM_VALUE: HistoryStat, or STAT_NONE for the current value
    };
    uint16_t color;         // RGB565, not used with autoColor
    uint8_t source;         // Measurement, or MEASUREMENT_NONE
    uint8_t font : 2;       // ScreenFont
    uint8_t align : 2;      // 0 left, 1 center, 2 right
    uint8_t autoColor : 1;  // Color of the thresholds of the source
    uint8_t fill : 1;
    uint8_t units : 1;  // ITEM_VALUE: with its units
    uint8_t icon : 1;   // ITEM_VALUE: with its icon
    union {
        uint8_t radius;  // ITEM_RECT: of the corners
        uint8_t hours;   // ITEM_CHART, and ITEM_VALUE with stat: the longest period
    };
};

struct ScreenTemplate {
    const ScreenItem *items;
    uint8_t itemCount;
    uint16_t background;
    const char *texts;  // Texts and labels of the items, one after the other
};

#ifdef SUPPORT_SCREEN_FILES

#include <esp_rom_crc.h>

#define SCREEN_FILE_FORMAT 1
#ifdef SUPPORT_EINK
#define SCREEN_BACKGROUND 2  // White, in screenColorNames
#else
#define SCREEN_BACKGROUND 1  // Black
#endif
#define SCREEN_FILE_MAX_SIZE 4096  // Bytes
#define SCREEN_FILE_MAX_ITEMS 32
#define SCREEN_FILE_MAX_TEXT 32     // Characters of each text
#define SCREEN_FILE_TEXTS_SIZE 257  // Bytes of all the texts, and an empty one
#define SCREEN_SHORT_NAME_SIZE 17   // Bytes of the name for the menu

const char screenFileNoMemory[] = "memory";  // The only error that can go away by itself

// What is on the display now for each item, to draw only the changes
struct ScreenItemState {
    int16_t left;
    int16_t right;
    uint16_t color;
    bool hidden;    // The device does not have its measurement
    uint32_t text;  // Checksum
};

struct ScreenFile {
    ScreenTemplate screen;
    char name[SCREEN_SHORT_NAME_SIZE];
    ScreenItemState state[SCREEN_FILE_MAX_ITEMS];
    ScreenItem items[SCREEN_FILE_MAX_ITEMS];
    char texts[SCREEN_FILE_TEXTS_SIZE];

    void setTemplate(uint8_t itemCount, uint16_t background) {
        screen = {items, itemCount, background, texts};
    }
};

// Lists of names. The position of each one is its number in the firmware
const char screenItemNames[] = "icons\0battery\0batteryVoltage\0value\0units\0text\0line\0rect\0chart\0";  // From ITEM_STATUS_ICONS
const char screenSourceNames[] = "co2\0temperature\0humidity\0pm25\0pm1\0pm4\0pm10\0";
const uint8_t screenSources[] = {MEASUREMENT_CO2, MEASUREMENT_TEMPERATURE, MEASUREMENT_HUMIDITY, MEASUREMENT_PM25, MEASUREMENT_PM1, MEASUREMENT_PM4, MEASUREMENT_PM10, MEASUREMENT_NONE};
const char screenFontNames[] = "small\0big\0mini\0";
const char screenStatNames[] = "min\0max\0average\0period\0";  // From STAT_MIN
const char screenAlignNames[] = "left\0center\0right\0";
const char screenColorNames[] = "auto\0black\0white\0lightgrey\0darkgrey\0red\0orange\0yellow\0green\0cyan\0skyblue\0blue\0magenta\0";  // As in TFT_eSPI
const uint16_t screenColors[] = {0, 0x0000, 0xFFFF, 0xD69A, 0x7BEF, 0xF800, 0xFDA0, 0xFFE0, 0x07E0, 0x07FF, 0x867D, 0x001F, 0xF81F};

int findScreenName(const char *name, const char *names) {
    if (name == nullptr) return -1;
    for (int i = 0; *names; i++, names += strlen(names) + 1) {
        if (strcmp(name, names) == 0) return i;
    }
    return -1;
}

// Reads one JSON object. After the first wrong value, "error" has its name and the rest are not checked
struct ScreenReader {
    const char *error = nullptr;
    JsonObjectConst object;

    int fail(const char *key) {
        if (error == nullptr) error = key;
        return 0;
    }

    int number(const char *key, int low, int high) {
        JsonVariantConst value = object[key];
        const int result = value.as<int>();
        return (value.is<int>() && (result >= low) && (result <= high)) ? result : fail(key);
    }

    // A name of the list, or the default value if there is none (-1: it is compulsory)
    int name(const char *key, const char *names, int defaultValue) {
        JsonVariantConst value = object[key];
        if (value.isNull() && (defaultValue >= 0)) return defaultValue;
        const int result = findScreenName(value.as<const char *>(), names);
        return (result >= 0) ? result : fail(key);
    }

    const char *text(const char *key, size_t maxLength, bool compulsory) {
        JsonVariantConst value = object[key];
        const char *result = value.as<const char *>();
        const size_t length = result ? strlen(result) : 0;
        if ((length > maxLength) || (compulsory && (length == 0)) || (!result && !value.isNull())) fail(key);
        return error ? "" : result;
    }

    bool flag(const char *key) {
        JsonVariantConst value = object[key];
        if (!value.isNull() && !value.is<bool>()) fail(key);
        return value.as<bool>();
    }

    // A name of screenColorNames or #RRGGBB, as RGB565. With one color, only automatic, black and white
    uint16_t color(const char *key, int defaultName, bool &isAuto) {
#ifdef SCREEN_ONE_COLOR
        const int index = name(key, "auto\0black\0white\0", defaultName);
#else
        const char *value = object[key].as<const char *>();
        if (value && (value[0] == '#')) {
            if ((strlen(value) != 7) || (strspn(value + 1, "0123456789abcdefABCDEF") != 6)) fail(key);
            const uint32_t rgb = strtoul(value + 1, nullptr, 16);
            isAuto = false;
            return ((rgb >> 8) & 0xF800) | ((rgb >> 5) & 0x07E0) | ((rgb >> 3) & 0x001F);
        }
        const int index = name(key, screenColorNames, defaultName);
#endif
        isAuto = (index == 0);
        return screenColors[index];
    }
};

// The beginning of a name, for the menu, whose font only has ASCII characters
void setShortName(char *shortName, const char *name) {
    size_t length = 0;
    for (; *name && (length < SCREEN_SHORT_NAME_SIZE - 1); name++) {
        if ((*name & 0xC0) == 0x80) continue;  // The rest of a character of several bytes
        shortName[length++] = ((*name >= ' ') && (*name <= '~')) ? *name : '?';
    }
    shortName[length] = 0;
}

// Turns the JSON into a screen for a display of width x height. Returns nullptr if it is valid; if not, the
// name of the wrong value, and in wrongItem the item that has it (-1 if it is outside the items).
// The JSON is not const because that would add another copy of the JSON reader to the firmware (1.3 KB).
const char *parseScreenFile(String &json, int width, int height, ScreenFile &file, int &wrongItem) {
    wrongItem = -1;
    JsonDocument doc;
    const DeserializationError jsonError = deserializeJson(doc, json, DeserializationOption::NestingLimit(3));
    if (jsonError) return (jsonError == DeserializationError::NoMemory) ? screenFileNoMemory : "JSON";

    ScreenReader reader;
    reader.object = doc.as<JsonObjectConst>();
    reader.number("format", SCREEN_FILE_FORMAT, SCREEN_FILE_FORMAT);
    for (const char *c = reader.text("id", 16, true); *c; c++) {
        if (!islower(*c) && !isdigit(*c) && (*c != '-')) reader.fail("id");
    }
    setShortName(file.name, reader.text("name", 32, true));
    reader.text("author", 64, false);
    reader.text("license", 64, false);
    reader.name("display", SCREEN_DISPLAY "\0", -1);
    JsonVariantConst size = reader.object["size"];
    if ((size.size() != 2) || !size[0].is<int>() || !size[1].is<int>() || (size[0] != width) || (size[1] != height)) reader.fail("size");
    bool isAuto;
    const uint16_t background = reader.color("background", SCREEN_BACKGROUND, isAuto);
    if (isAuto) reader.fail("background");
    JsonArrayConst items = reader.object["items"].as<JsonArrayConst>();
    if ((items.size() == 0) || (items.size() > SCREEN_FILE_MAX_ITEMS)) reader.fail("items");
    if (reader.error) return reader.error;

    file.texts[0] = 0;  // For the values without label
    size_t textsUsed = 1;
    for (JsonObjectConst object : items) {
        ScreenItem &item = file.items[++wrongItem];
        reader.object = object;
        item = {};
        item.type = (ScreenItemType)(ITEM_STATUS_ICONS + reader.name("type", screenItemNames, -1));
        item.x = reader.number("x", 0, width);
        item.y = reader.number("y", 0, height - 1);
        const bool isMeasurement = (item.type == ITEM_VALUE) || (item.type == ITEM_UNITS) || (item.type == ITEM_CHART);
        item.source = screenSources[reader.name("source", screenSourceNames, isMeasurement ? -1 : (int)sizeof(screenSources) - 1)];
        item.font = reader.name("font", screenFontNames, FONT_ROLE_SMALL);
        item.align = reader.name("align", screenAlignNames, 0);
#ifdef SCREEN_ONE_COLOR
        item.color = reader.color("color", 0, isAuto);  // The opposite of what is below
#else
        item.color = reader.color("color", isMeasurement ? 0 : 2, isAuto);
        if (isAuto && (item.source == MEASUREMENT_NONE)) reader.fail("color");
#endif
        item.autoColor = isAuto;
        const char *key = (item.type == ITEM_TEXT) ? "text" : "label";
        const char *text = nullptr;
        if ((item.type == ITEM_TEXT) || (item.type == ITEM_VALUE)) text = reader.text(key, SCREEN_FILE_MAX_TEXT, item.type == ITEM_TEXT);
        if (text != nullptr) {
            if (textsUsed + strlen(text) >= sizeof(file.texts)) reader.fail(key);
            // The only characters of the small font
            for (const char *c = text; *c; c++) {
                if ((c[0] == '\xC2') && (c[1] == '\xB0')) {
                    c++;
                } else if ((*c < ' ') || (*c > '~')) {
                    reader.fail(key);
                }
            }
            if (reader.error) return reader.error;
            item.x2 = textsUsed;
            strcpy(file.texts + textsUsed, text);
            textsUsed += strlen(text) + 1;
        }
        const bool hasStat = (item.type == ITEM_VALUE) && !object["stat"].isNull();
        if (hasStat || (item.type == ITEM_CHART)) {
            if (hasStat) item.stat = STAT_MIN + reader.name("stat", screenStatNames, -1);
            item.hours = object["hours"].isNull() ? HISTORY_MAX_HOURS : reader.number("hours", 1, HISTORY_MAX_HOURS);
            if ((item.source != MEASUREMENT_CO2) && (item.source != MEASUREMENT_PM25)) reader.fail("source");  // The ones with history
        }
        if (item.type == ITEM_VALUE) {
            item.units = reader.flag("units");
            item.icon = reader.flag("icon");
            if (item.icon && (item.source != MEASUREMENT_TEMPERATURE) && (item.source != MEASUREMENT_HUMIDITY)) reader.fail("icon");
        } else if (item.type == ITEM_LINE) {
            item.x2 = reader.number("x2", 0, width - 1);
            item.y2 = reader.number("y2", 0, height - 1);
        } else if ((item.type == ITEM_RECT) || (item.type == ITEM_CHART)) {
            const int itemWidth = reader.number("width", 1, width - item.x);
            const int itemHeight = reader.number("height", 1, height - item.y);
            item.x2 = item.x + itemWidth - 1;
            item.y2 = item.y + itemHeight - 1;
            item.fill = reader.flag("fill");
            if ((item.type == ITEM_RECT) && !object["radius"].isNull()) item.radius = reader.number("radius", 0, min(itemWidth, itemHeight) / 2);
        }
        // The big and mini fonts only have some characters. With one color, only the big one
        const bool isBig = (item.font == FONT_ROLE_BIG);
#ifdef SCREEN_ONE_COLOR
        if (isBig &&
#else
        if ((item.font != FONT_ROLE_SMALL) &&
#endif
            !((item.type == ITEM_VALUE) && isBig && !text && !item.units && !item.icon) &&
            !((item.type == ITEM_UNITS) && !isBig && (item.source == MEASUREMENT_CO2)) &&
            !((item.type == ITEM_TEXT) && text && (text[strspn(text, isBig ? "0123456789.-" : "mp")] == 0))) reader.fail("font");
        if (reader.error) return reader.error;
    }
    file.setTemplate(wrongItem + 1, background);
    return nullptr;
}

// The installed screens in low power mode, in RTC memory: the timer wakes do not read the files. Not initialized, so
// it takes no flash, and it is only valid with its checksum. Each screen is a KeptScreen, its items and its texts
#define KEPT_SCREENS_SIZE 2048  // Bytes. A screen usually takes from 100 to 350, and 800 at most

struct KeptScreen {
    uint8_t id;
    uint8_t itemCount;
    uint16_t textsSize;
    uint16_t background;
    char name[SCREEN_SHORT_NAME_SIZE];
};

struct KeptScreens {
    uint32_t checksum;      // Of all the rest
    uint32_t listChecksum;  // Of the list of screens it was made with, or 0 to make it again
    uint16_t used;          // Bytes of data
    uint8_t installed;      // As installedScreens
    uint8_t withCO2;
    uint8_t data[KEPT_SCREENS_SIZE - 12];

    uint32_t getChecksum() const {
        return esp_rom_crc32_le(KEPT_SCREENS_SIZE, (const uint8_t *)&listChecksum, offsetof(KeptScreens, data) - offsetof(KeptScreens, listChecksum) + used);
    }

    bool isValid() const {
        return (used <= sizeof(data)) && (checksum == getChecksum());
    }

    // Returns false if it does not fit. The order of the calls is the priority
    bool add(uint8_t id, const ScreenFile &file) {
        KeptScreen kept = {id, file.screen.itemCount, 1, file.screen.background, {}};
        memcpy(kept.name, file.name, sizeof(kept.name));
        for (uint8_t i = 0; i < kept.itemCount; i++) {
            const ScreenItem &item = file.items[i];
            if ((item.type == ITEM_TEXT) || (item.type == ITEM_VALUE)) kept.textsSize = max((int)kept.textsSize, item.x2 + (int)strlen(file.texts + item.x2) + 1);
        }
        const size_t itemsSize = kept.itemCount * sizeof(ScreenItem);
        if (used + sizeof(kept) + itemsSize + kept.textsSize > sizeof(data)) return false;
        memcpy(data + used, &kept, sizeof(kept));
        memcpy(data + used + sizeof(kept), file.items, itemsSize);
        memcpy(data + used + sizeof(kept) + itemsSize, file.texts, kept.textsSize);
        used += sizeof(kept) + itemsSize + kept.textsSize;
        return true;
    }

    // Reads the screen at a position, and moves it to the next one. Without a file, only its header. Returns false at the end
    bool read(size_t &position, KeptScreen &kept, ScreenFile *file = nullptr) const {
        if (position + sizeof(kept) > used) return false;
        memcpy(&kept, data + position, sizeof(kept));
        const size_t itemsSize = kept.itemCount * sizeof(ScreenItem);
        const uint8_t *items = data + position + sizeof(kept);
        position += sizeof(kept) + itemsSize + kept.textsSize;
        if ((position > used) || (kept.itemCount > SCREEN_FILE_MAX_ITEMS) || (kept.textsSize > SCREEN_FILE_TEXTS_SIZE)) return false;
        if (file != nullptr) {
            memcpy(file->items, items, itemsSize);
            memcpy(file->texts, items + itemsSize, kept.textsSize);
            memcpy(file->name, kept.name, sizeof(kept.name));
            file->setTemplate(kept.itemCount, kept.background);
        }
        return true;
    }
};
static_assert(sizeof(KeptScreens) == KEPT_SCREENS_SIZE, "KeptScreens must not have gaps");

#endif  // SUPPORT_SCREEN_FILES
#endif  // CO2_Gadget_ScreenFile_h
