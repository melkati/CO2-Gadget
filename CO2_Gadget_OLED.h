
#ifndef CO2_Gadget_OLED_h
#define CO2_Gadget_OLED_h

#ifdef SUPPORT_OLED

// clang-format off
/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                          SETUP OLED DISPLAY FUNCTIONALITY                         *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
// clang-format on
// #include <U8x8lib.h>
#include <U8g2lib.h>

#include "bootlogo.h"
#include "icons.h"
U8G2_SH1106_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE);  // Frame Buffer: clearBuffer/sendBuffer. More RAM usage, Faster
// U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);  // Frame Buffer: u8g2.clearBuffer, u8g2.sendBuffer. Less RAM usage, Slower

char oled_msg[20];
int displayWidth = 128;
int displayHeight = 64;
// #define MENUFONT u8g2_font_6x10_mf
#define MENUFONT u8g2_font_5x8_mf

typedef uint8_t MonoColor;
#define MONO_BLACK 0
#define MONO_WHITE 1  // Lit
#define SCREEN_W 128
#define SCREEN_H 64
#define SCREEN_MIN_FREE_HEAP 16000
#include "CO2_Gadget_ScreenFile.h"
#include "CO2_Gadget_ScreenStore.h"

static bool oledInitialized = false;

void setDisplayReverse(bool reverse) {
    if (reverse) {
        Serial.printf("-->[OLED] Set display reversed\n");
        u8g2.setDisplayRotation(U8G2_R2);
    } else {
        Serial.printf("-->[OLED] Set display normal\n");
        u8g2.setDisplayRotation(U8G2_R0);
    }
    shouldRedrawDisplay = true;
}

// https://github.com/olikraus/u8g2/wiki/u8g2reference#setpowersave
void displaySleep(bool value) {
    if (!oledInitialized) return;
    u8g2.setPowerSave(value);
}

void turnOffDisplay() {
    displaySleep(true);
    actualDisplayBrightness = 0;
}

void setDisplayBrightness(uint16_t newBrightness) {
    if (!oledInitialized) return;
    if (newBrightness == 0) {
        turnOffDisplay();
        return;
    }
    Serial.printf("-->[OLED] Setting display brightness value at %d\n", newBrightness);
    if (actualDisplayBrightness == 0) u8g2.setPowerSave(0);
    u8g2.setContrast(newBrightness);
    actualDisplayBrightness = newBrightness;
}

void displaySplashScreen() {
    u8g2.clearDisplay();
    u8g2.firstPage();
    do {
        // u8g2.drawXBMP(30, 0, 59, 20, eMarieteLogo);
        // u8g2.drawXBM(7, 23, 46, 36, CO2Logo);
        // u8g2.drawXBM(60, 32, 61, 23, GadgetLogo);
        u8g2.drawXBM(0, 0, 128, 64, splash);
    } while (u8g2.nextPage());
    u8g2.setFont(MENUFONT);
}

/***************************************************************************************
** Function name:           displayNotification
** Description:             Display a boxed  notification in the display
***************************************************************************************/
// parameters:
//      notificationText = string to display.
//      notificationTypes one of enum notificationTypes notifyNothing, notifyInfo, notifyWarning, notifyError
bool displayNotification(String notificationText, notificationTypes notificationType) {
    uint16_t textColor, boxColor, backgroundColor, boxMarging = 15;
    return true;
}

bool displayNotification(String notificationText, String notificationText2, notificationTypes notificationType) {
    uint16_t textColor, boxColor, backgroundColor, boxMarging = 15;
    return true;
}

void initDisplay(bool fastMode = false) {  // fastMode: after a deep sleep. Here it only avoids reading the files of the screens
#ifdef SUPPORT_SCREEN_FILES
    if (fastMode) {
        restoreKeptScreens();
    } else {
        findInstalledScreens();
    }
#endif
    oledInitialized = u8g2.begin();
    Serial.printf("-->[OLED] Initialized: \t#%s#\n",
                  ((oledInitialized) ? "OK" : "Failed"));
    u8g2.firstPage();
    do {
        u8g2.setFont(u8g2_font_ncenB12_tr);
        u8g2.drawStr(0, 15, "  eMariete.com");
        u8g2.drawStr(0, 33, "   CO2 Gadget");
        u8g2.drawStr(0, 51, "  Air  Quality");
    } while (u8g2.nextPage());
    u8g2.setFont(MENUFONT);
    if (displayReverse) {
        u8g2.setDisplayRotation(U8G2_R2);
    } else {
        u8g2.setDisplayRotation(U8G2_R0);
    }
    setDisplayBrightness(DisplayBrightness);
    displaySplashScreen();
    delay(1000);
}

// Takes over the screen during a calibration, and without readings. Sets forceRedraw when the readings must come back.
bool showCalibrationNotice(bool &forceRedraw) {
    static String shown;
    static String shownKind;
    String line1, line2, line3;
    if (!getCalibrationNotice(line1, line2, line3, true)) {
        if (shown.length() || shownKind.length()) forceRedraw = true;
        shown = "";
        shownKind = "";
        return false;
    }
    const String notice = line1 + "\n" + line2 + "\n" + line3;
    // Ignore the 1-second timer ticks when deciding whether a new notice should wake the panel.
    String kind = line1;
    if (line2.endsWith(" or more")) {
        kind += "\n#";
    } else if (line1 != "Waiting for the") {
        kind += "\n" + line2 + "\n" + line3;
    }
    bool wakeForNotice = false;
    if (shownKind != kind) {
        shownKind = kind;
        wakeForNotice = (actualDisplayBrightness == 0);
        lastTimeButtonPressed = millis();
        forceRedraw = true;
    } else if (!forceRedraw && (shown == notice)) {
        return true;
    }
    if (!wakeForNotice && (actualDisplayBrightness == 0)) return true;
    shown = notice;
    u8g2.firstPage();
    do {
        u8g2.setFont(u8g2_font_5x7_tf);
        u8g2.drawStr(0, 16, line1.c_str());
        u8g2.drawStr(0, 32, line2.c_str());
        u8g2.drawStr(0, 48, line3.c_str());
    } while (u8g2.nextPage());
    u8g2.setFont(MENUFONT);
    if (wakeForNotice) setDisplayBrightness(DisplayBrightness);
    return true;
}

MonoColor getOppositeColor(MonoColor color);  // CO2_Gadget_ScreenMono.h

// Drawing for CO2_Gadget_ScreenMono.h
const uint8_t *const monoFonts[] = {u8g2_font_6x13B_tf, u8g2_font_7Segments_26x42_mn, u8g2_font_5x7_tf};  // By ScreenFont
const uint8_t monoFontAscent[] = {9, 42, 6};
const uint8_t monoFontHeight[] = {11, 42, 7};
#define MONO_BIG_DIGIT_WIDTH 32
#define MONO_BIG_MARGIN 2  // Around a value drawn inverted

// The library uses 8 bits for the positions: the part before 0 is left out here
void drawMonoRect(int16_t x, int16_t y, int16_t width, int16_t height, uint8_t radius, bool fill, MonoColor color) {
    if (x < 0) {
        width += x;
        x = 0;
    }
    if (y < 0) {
        height += y;
        y = 0;
    }
    if ((width <= 0) || (height <= 0)) return;
    radius = min((int)radius, (min(width, height) - 2) / 2);
    u8g2.setDrawColor(color);
    if (radius < 1) {
        fill ? u8g2.drawBox(x, y, width, height) : u8g2.drawFrame(x, y, width, height);
    } else {
        fill ? u8g2.drawRBox(x, y, width, height, radius) : u8g2.drawRFrame(x, y, width, height, radius);
    }
}

void drawMonoLine(int16_t x, int16_t y, int16_t x2, int16_t y2, MonoColor color) {
    u8g2.setDrawColor(color);
    u8g2.drawLine(x, y, x2, y2);
}

int16_t getMonoTextWidth(const String &text, uint8_t font) {
    u8g2.setFont(monoFonts[font]);
    return u8g2.getUTF8Width(text.c_str());
}

void drawMonoText(int16_t x, int16_t y, const String &text, uint8_t font, MonoColor color) {
    u8g2.setFont(monoFonts[font]);
    u8g2.setDrawColor(color);
    u8g2.drawUTF8(x, y + monoFontAscent[font], text.c_str());
}

void drawMonoDigit(int16_t x, int16_t y, char digit, MonoColor color) {
    u8g2.setFont(monoFonts[FONT_ROLE_BIG]);
    u8g2.setDrawColor(color);
    u8g2.drawGlyph(x, y + monoFontAscent[FONT_ROLE_BIG], digit);
}

void drawMonoIcon(int16_t x, int16_t y, uint8_t measurement, MonoColor color) {
    u8g2.setDrawColor(color);
    u8g2.drawBitmap(x, y, 2, 16, (measurement == MEASUREMENT_TEMPERATURE) ? iconTempBW : iconHumidityBW);
}

void drawMonoBattery(int16_t x, int16_t y, MonoColor color) {
    if (workingOnExternalPower) {
        drawMonoRect(x + 16, y, 16, 16, 0, true, color);
        u8g2.setDrawColor(getOppositeColor(color));
        u8g2.drawBitmap(x + 16, y, 2, 16, iconUSB);
        return;
    }
    drawMonoRect(x, y + 4, 2, 6, 0, true, color);
    drawMonoRect(x + 2, y, 27, 14, 3, false, color);
    for (uint8_t i = 0; i < 4; i++) {
        if (batteryLevel > 80 - i * 20) drawMonoRect(x + 6 + i * 5, y + 2, 4, 10, 0, true, color);
    }
}

// In these icons the bits are the background. While there is a problem, they are drawn inverted
void drawMonoStatusIcon(int16_t x, int16_t y, const uint8_t *icon, bool isTroubled, MonoColor color) {
    if (isTroubled) color = getOppositeColor(color);
    drawMonoRect(x, y, 16, 16, 0, true, color);
    u8g2.setDrawColor(getOppositeColor(color));
    u8g2.drawBitmap(x, y, 2, 16, icon);
}

void drawMonoStatusIcons(int16_t x, int16_t y, MonoColor color) {
    if (!displayShowStatusIcons) return;
    if (enableBLE && activeBLE) {
        u8g2.setDrawColor(color);
        u8g2.drawBitmap(x, y, 2, 16, iconBluetoothBW);
    }
#ifdef SUPPORT_BTHOME_BLE
    if (enableBLE && activeBTHome) drawMonoStatusIcon(x + 20, y, iconBTHome, false, color);
#endif
    if (activeWIFI) drawMonoStatusIcon(x + 40, y, iconWiFi, troubledWIFI, color);
#ifdef SUPPORT_MQTT
    if (activeMQTT) drawMonoStatusIcon(x + 60, y, iconMQTT, troubledMQTT, color);
#endif
#ifdef SUPPORT_ESPNOW
    if (activeESPNOW) drawMonoStatusIcon(x + 80, y, iconEspNow, troubledESPNOW, color);
#endif
}

// Built-in screens. type, x, y, x2 (position of the text), y2, color, source, font, align, autoColor, fill, units, icon, radius
const ScreenItem monoClimateItems[] = {
    {ITEM_VALUE, 64, 0, 0, 0, 0, MEASUREMENT_TEMPERATURE, FONT_ROLE_BIG, 1, 1, 0, 0, 0, 0},
    {ITEM_UNITS, 66, 53, 0, 0, 0, MEASUREMENT_TEMPERATURE, FONT_ROLE_SMALL, 1, 1, 0, 0, 0, 0},
    {ITEM_VALUE, 2, 53, 0, 0, 0, MEASUREMENT_CO2, FONT_ROLE_SMALL, 0, 1, 0, 1, 0, 0},
    {ITEM_VALUE, 126, 53, 0, 0, 0, MEASUREMENT_HUMIDITY, FONT_ROLE_SMALL, 2, 1, 0, 1, 1, 0}};
const ScreenItem monoParticlesItems[] = {
    {ITEM_VALUE, 64, 0, 0, 0, 0, MEASUREMENT_PM25, FONT_ROLE_BIG, 1, 1, 0, 0, 0, 0},
    {ITEM_TEXT, 64, 45, 1, 0, 0, MEASUREMENT_NONE, FONT_ROLE_MINI, 1, 1, 0, 0, 0, 0},
    {ITEM_VALUE, 0, 55, 0, 0, 0, MEASUREMENT_TEMPERATURE, FONT_ROLE_MINI, 0, 1, 0, 1, 0, 0},
    {ITEM_VALUE, 68, 55, 0, 0, 0, MEASUREMENT_CO2, FONT_ROLE_MINI, 1, 1, 0, 1, 0, 0},
    {ITEM_VALUE, 128, 55, 0, 0, 0, MEASUREMENT_HUMIDITY, FONT_ROLE_MINI, 2, 1, 0, 1, 0, 0}};
const ScreenItem monoSummaryItems[] = {{ITEM_SUMMARY, 0, 0, 0, 0, 0, MEASUREMENT_NONE, 0, 0, 1, 0, 0, 0, 0}};
const char monoTexts[] = "\0PM2.5 ug/m3";
#define MONO_SCREEN(items) {items, sizeof(items) / sizeof(items[0]), 0, monoTexts}
const ScreenTemplate monoClimateScreen = MONO_SCREEN(monoClimateItems);
const ScreenTemplate monoParticlesScreen = MONO_SCREEN(monoParticlesItems);
const ScreenTemplate monoSummaryScreen = MONO_SCREEN(monoSummaryItems);

#include "CO2_Gadget_ScreenMono.h"

void displayShowValues(bool forceRedraw = false) {
    if (endRequestedScreen()) forceRedraw = true;
    if (showCalibrationNotice(forceRedraw)) {
        carouselMillis = getCarouselMillis();
        return;
    }
    if (updateCarousel()) forceRedraw = true;
    const uint8_t screen = getMonoScreen();
    if ((screen == SCREEN_MAIN) && ((co2 == 0) || (co2 > 9999))) return;
    if (forceRedraw) {
        thresholdsManager.updatePreviousValues(DISPLAY_SHOW, co2, temp, hum);
    } else {
        if (!passesThresholds(DISPLAY_SHOW) && !isMonoChartOld(screen)) return;
    }
    if (screen != SCREEN_MAIN) {
        u8g2.setFontMode(1);  // Without background, as the bitmaps
        u8g2.setBitmapMode(1);
        u8g2.firstPage();
        do {
            drawMonoScreen(screen);
        } while (u8g2.nextPage());
        // As the menu and the notices expect them
        u8g2.setFontMode(0);
        u8g2.setBitmapMode(0);
        u8g2.setDrawColor(1);
        u8g2.setFont(MENUFONT);
        return;
    }
    String co2Str = String(co2);
    if (co2Str.length() < 4) {
        co2Str = " " + co2Str;
    }
    u8g2.firstPage();
    do {
        u8g2.setFont(u8g2_font_7Segments_26x42_mn);
        u8g2.setCursor(0, 44);
        u8g2.print(co2Str);
        u8g2.setFont(u8g2_font_5x7_tf);
        u8g2.setCursor(110, 51);
        u8g2.print("ppm");
        if (displayShowTemperature) {
            u8g2.setCursor(1, u8g2.getDisplayHeight());
            u8g2.print("T: ");
            u8g2.print(showFahrenheit ? tempFahrenheit : temp, 1);
            u8g2.print(showFahrenheit ? "F" : "C");
        }
        if (displayShowHumidity) {
            u8g2.setCursor(85, u8g2.getDisplayHeight());
            u8g2.print("HR: ");
            u8g2.print(hum, 0);
            u8g2.print("%");
        }
    } while (u8g2.nextPage());
    u8g2.setFont(MENUFONT);
}

#endif  // SUPPORT_OLED
#endif  // CO2_Gadget_OLED_h
