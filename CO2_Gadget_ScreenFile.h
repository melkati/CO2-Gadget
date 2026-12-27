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
    ITEM_RECT   // Top left corner in x, y and bottom right corner in x2, y2
};

enum ScreenFont : uint8_t { FONT_ROLE_SMALL,
                            FONT_ROLE_BIG,
                            FONT_ROLE_MINI };

struct ScreenItem {
    ScreenItemType type;
    int16_t x;
    int16_t y;
    int16_t x2;  // Position of the text in ScreenTemplate::texts for ITEM_TEXT
    int16_t y2;
    uint16_t color;         // RGB565, not used with autoColor
    uint8_t source;         // Measurement, or MEASUREMENT_NONE
    uint8_t font : 2;       // ScreenFont
    uint8_t align : 2;      // 0 left, 1 center, 2 right
    uint8_t autoColor : 1;  // Color of the thresholds of the source
    uint8_t fill : 1;
};

struct ScreenTemplate {
    const ScreenItem *items;
    uint8_t itemCount;
    uint16_t background;
    const char *texts;  // Texts of ITEM_TEXT, one after the other
};

#ifdef SUPPORT_SCREEN_FILES

#define SCREEN_FILE_FORMAT 1
#define SCREEN_FILE_MAX_SIZE 4096  // Bytes
#define SCREEN_FILE_MAX_ITEMS 32
#define SCREEN_FILE_MAX_TEXT 32     // Characters of each text
#define SCREEN_FILE_TEXTS_SIZE 256  // Bytes of all the texts

// What is on the display now for each item, to draw only the changes
struct ScreenItemState {
    int16_t left;
    int16_t right;
    uint16_t color;
    char shown[8];
};

struct ScreenFile {
    ScreenTemplate screen;
    ScreenItemState state[SCREEN_FILE_MAX_ITEMS];
    ScreenItem items[SCREEN_FILE_MAX_ITEMS];
    char texts[SCREEN_FILE_TEXTS_SIZE];
};

// Lists of names. The position of each one is its number in the firmware
const char screenItemNames[] = "icons\0battery\0voltage\0value\0units\0text\0line\0rect\0";  // From ITEM_STATUS_ICONS
const char screenSourceNames[] = "co2\0temperature\0humidity\0pm25\0";                       // From MEASUREMENT_CO2
const char screenFontNames[] = "small\0big\0mini\0";
const char screenAlignNames[] = "left\0center\0right\0";
const char screenColorNames[] = "auto\0black\0white\0gray\0red\0orange\0yellow\0green\0cyan\0blue\0";
const uint16_t screenColors[] = {0, 0x0000, 0xFFFF, 0xD69A, 0xF800, 0xFDA0, 0xFFE0, 0x07E0, 0x07FF, 0x001F};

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

    // A name of screenColorNames or #RRGGBB, as RGB565
    uint16_t color(const char *key, int defaultName, bool &isAuto) {
        const char *value = object[key].as<const char *>();
        if (value && (value[0] == '#')) {
            if ((strlen(value) != 7) || (strspn(value + 1, "0123456789abcdefABCDEF") != 6)) fail(key);
            const uint32_t rgb = strtoul(value + 1, nullptr, 16);
            isAuto = false;
            return ((rgb >> 8) & 0xF800) | ((rgb >> 5) & 0x07E0) | ((rgb >> 3) & 0x001F);
        }
        const int index = name(key, screenColorNames, defaultName);
        isAuto = (index == 0);
        return screenColors[index];
    }
};

// Turns the JSON into a screen for a display of width x height. Returns nullptr if it is valid; if not, the
// name of the wrong value, and in wrongItem the item that has it (-1 if it is outside the items).
// The JSON is not const because that would add another copy of the JSON reader to the firmware (1.3 KB).
const char *parseScreenFile(String &json, int width, int height, ScreenFile &file, int &wrongItem) {
    wrongItem = -1;
    JsonDocument doc;
    if (deserializeJson(doc, json, DeserializationOption::NestingLimit(3))) return "JSON";

    ScreenReader reader;
    reader.object = doc.as<JsonObjectConst>();
    reader.number("format", SCREEN_FILE_FORMAT, SCREEN_FILE_FORMAT);
    for (const char *c = reader.text("id", 16, true); *c; c++) {
        if (!islower(*c) && !isdigit(*c) && (*c != '-')) reader.fail("id");
    }
    reader.text("name", 32, true);
    reader.text("author", 64, false);
    reader.text("license", 64, false);
    reader.name("display", "tft\0", -1);
    JsonVariantConst size = reader.object["size"];
    if ((size.size() != 2) || (size[0].as<int>() != width) || (size[1].as<int>() != height)) reader.fail("size");
    bool isAuto;
    file.screen.background = reader.color("background", 1, isAuto);
    if (isAuto) reader.fail("background");
    JsonArrayConst items = reader.object["items"].as<JsonArrayConst>();
    if ((items.size() == 0) || (items.size() > SCREEN_FILE_MAX_ITEMS)) reader.fail("items");
    if (reader.error) return reader.error;

    size_t textsUsed = 0;
    for (JsonObjectConst object : items) {
        ScreenItem &item = file.items[++wrongItem];
        reader.object = object;
        item = {};
        item.type = (ScreenItemType)(ITEM_STATUS_ICONS + reader.name("type", screenItemNames, -1));
        item.x = reader.number("x", 0, width);
        item.y = reader.number("y", 0, height - 1);
        const bool isMeasurement = (item.type == ITEM_VALUE) || (item.type == ITEM_UNITS);
        item.source = MEASUREMENT_CO2 + reader.name("source", screenSourceNames, isMeasurement ? -1 : MEASUREMENT_NONE - MEASUREMENT_CO2);
        item.font = reader.name("font", screenFontNames, FONT_ROLE_SMALL);
        item.align = reader.name("align", screenAlignNames, 0);
        item.color = reader.color("color", isMeasurement ? 0 : 2, isAuto);
        item.autoColor = isAuto;
        if (isAuto && (item.source == MEASUREMENT_NONE)) reader.fail("color");
        if (item.type == ITEM_TEXT) {
            const char *text = reader.text("text", SCREEN_FILE_MAX_TEXT, true);
            if (textsUsed + strlen(text) >= sizeof(file.texts)) reader.fail("text");
            // The only characters of the small font
            for (const char *c = text; *c; c++) {
                if ((c[0] == '\xC2') && (c[1] == '\xB0')) {
                    c++;
                } else if ((*c < ' ') || (*c > '~')) {
                    reader.fail("text");
                }
            }
            if (reader.error) return reader.error;
            item.x2 = textsUsed;
            strcpy(file.texts + textsUsed, text);
            textsUsed += strlen(text) + 1;
        } else if (item.type == ITEM_LINE) {
            item.x2 = reader.number("x2", 0, width - 1);
            item.y2 = reader.number("y2", 0, height - 1);
        } else if (item.type == ITEM_RECT) {
            item.x2 = item.x + reader.number("w", 1, width - item.x) - 1;
            item.y2 = item.y + reader.number("h", 1, height - item.y) - 1;
            item.fill = object["fill"].as<bool>();
            if (!object["fill"].isNull() && !object["fill"].is<bool>()) reader.fail("fill");
        }
        if (reader.error) return reader.error;
    }
    file.screen.items = file.items;
    file.screen.itemCount = wrongItem + 1;
    file.screen.texts = file.texts;
    return nullptr;
}

#endif  // SUPPORT_SCREEN_FILES
#endif  // CO2_Gadget_ScreenFile_h
