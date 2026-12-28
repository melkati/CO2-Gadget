// https://rop.nl/truetype2gfx/ to convert fonts to .h files
// https://oleddisplay.squix.ch/#/home
// https://tchapi.github.io/Adafruit-GFX-Font-Customiser/

#ifndef CO2_Gadget_EINK_h
#define CO2_Gadget_EINK_h

#ifdef SUPPORT_EINK
// #define DEBUG_EINK

// clang-format off
/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                          SETUP EINK DISPLAY FUNCTIONALITY                         *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
// clang-format on
#include <GxEPD2_BW.h>
#include <driver/rtc_io.h>

#if defined(EINKBOARDDEPG0213BN) || defined(EINKBOARD_WEACT_DEPG0213BN)
#define EINK_PANEL_213BN
// Partial refresh waveform of GxEPD2_213_BN with one change. In the original, black pixels that do not change get
// paler on every partial refresh, and more so if the panel is powered off in between. Here they are also driven to
// black, for 2 of the 10 frames that changed pixels get: the least that kept them as black as a full refresh.
const uint8_t lutPartial213BN[153] PROGMEM = {
    0x40, 0x40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // Black to black
    0xA0, 0x80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // Black to white
    0x50, 0x40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // White to black
    0x00, 0x80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // White to white
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,        // VCOM
    2, 8, 0, 0, 0, 0, 2,                       // Frames of phases A and B (2 + 8), repeated
    1, 0, 0, 0, 0, 0, 0,
    1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0, 0, 0,
};

class CO2GadgetPanel213BN : public GxEPD2_213_BN {
   public:
    using GxEPD2_213_BN::GxEPD2_213_BN;
    using GxEPD2_213_BN::refresh;
    void refresh(int16_t x, int16_t y, int16_t w, int16_t h) override {
        if (!_initial_refresh && !_power_is_on) {
            // The library writes the waveform before powering the panel on, but this command loads the factory settings
            // for the panel temperature. From about 28 C on they replace the waveform, and the whole image fades.
            _writeCommand(0x22);
            _writeData(0xf8);
            _writeCommand(0x20);
            _waitWhileBusy("_PowerOn", power_on_time);
            _power_is_on = true;
            _using_partial_mode = false;
        }
        if (!_initial_refresh && !_using_partial_mode) {
            _writeCommand(0x32);
            _writeDataPGM(lutPartial213BN, sizeof(lutPartial213BN));
            _using_partial_mode = true;  // Keeps the library from writing its own waveform
        }
        GxEPD2_213_BN::refresh(x, y, w, h);
    }
};
#endif

#ifndef RESETDURATION
#define RESETDURATION 2 // Default reset duration in seconds for WaveShare displays with clever reset circuit
#endif

#if defined(EINKBOARDDEPG0213BN) || defined(EINKBOARDGDEM0213B74) || defined(EINKBOARDGDEW0213M21)

#include "bootlogo.h"
#include "icons.h"
// #define EPD_SCLK SCK
// #define EPD_MISO 17
// #define EPD_DC 17
// #define EPD_MOSI MOSI
// #define EPD_CS SS
// #define EPD_RST 16
// #define EPD_BUSY 4

#ifdef EINKBOARDDEPG0213BN
#include <Digits_NotoSans_Bold46pt7b.h>
#include <NotoSans_SemiCondensed_Bold10pt7b.h>
const GFXfont SmallFont = NotoSans_SemiCondensed_Bold10pt7b;
const GFXfont BigFont = Digits_NotoSans_Bold46pt7b;
int displayWidth = 250;
int displayHeight = 122;
GxEPD2_BW<CO2GadgetPanel213BN, CO2GadgetPanel213BN::HEIGHT> display(CO2GadgetPanel213BN(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // DEPG0213BN https://s.click.aliexpress.com/e/_DDFb2gl
#endif
#ifdef EINKBOARDGDEM0213B74
#include <Digits_NotoSans_Bold46pt7b.h>
#include <NotoSans_SemiCondensed_Bold10pt7b.h>
const GFXfont SmallFont = NotoSans_SemiCondensed_Bold10pt7b;
const GFXfont BigFont = Digits_NotoSans_Bold46pt7b;
int displayWidth = 250;
int displayHeight = 122;
GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT> display(GxEPD2_213_B74(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEM0213B74 https://s.click.aliexpress.com/e/_DDFb2gl
#endif
#ifdef EINKBOARDGDEW0213M21
#include <Digits_NotoSans_Bold38pt7b.h>
#include <NotoSans_Bold6pt7b.h>
const GFXfont SmallFont = NotoSans_Bold6pt7b;
const GFXfont BigFont = Digits_NotoSans_Bold38pt7b;
int displayWidth = 212;
int displayHeight = 104;
// GxEPD2_BW<GxEPD2_213_flex, GxEPD2_213_flex ::HEIGHT> display(GxEPD2_213_flex(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));
// GxEPD2_BW<GxEPD2_213_T5D, GxEPD2_213_T5D ::HEIGHT> display(GxEPD2_213_T5D(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));
GxEPD2_BW<GxEPD2_213_M21, GxEPD2_213_M21 ::HEIGHT> display(GxEPD2_213_M21(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEW0213M21 104x212, SSD1608 (GDEW0213Z16LW) https://s.click.aliexpress.com/e/_DDFb2gl
#endif
#endif

#ifdef EINKBOARDGDEM029T94
#include <Digits_NotoSans_Bold48pt7b.h>
#include <NotoSans_Bold6pt7b.h>
const GFXfont SmallFont = NotoSans_Bold6pt7b;
const GFXfont BigFont = Digits_NotoSans_Bold48pt7b;
int displayWidth = 296;
int displayHeight = 128;

#include "bootlogo.h"  // Made with https://javl.github.io/image2cpp/
#include "icons.h"

// #define EPD_SCLK SCK
// #define EPD_MISO 17
// #define EPD_MOSI MOSI
// #define EPD_CS SS
// #define EPD_DC 27
// #define EPD_RST 25
// #define EPD_BUSY 32
GxEPD2_BW<GxEPD2_290_T94, GxEPD2_290_T94::HEIGHT> display(GxEPD2_290_T94(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEM029T94
// GxEPD2_BW<GxEPD2_290_T94_V2, GxEPD2_290_T94_V2::HEIGHT> display(GxEPD2_290_T94_V2(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEM029T94 V2 GDEM029T94  128x296, SSD1680, (FPC-7519 rev.b), Waveshare 2.9" V2 variant
// GxEPD2_BW<GxEPD2_290_BS, GxEPD2_290_BS::HEIGHT> display(GxEPD2_290_BS(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEM029T94 BS
// GxEPD2_BW<GxEPD2_290_GDEY029T94, GxEPD2_290_GDEY029T94::HEIGHT> display(GxEPD2_290_GDEY029T94(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEY029T94  128x296, SSD1680, (FPC-A005 20.06.15)
// GxEPD2_BW<GxEPD2_290_T5, GxEPD2_290_T5::HEIGHT> display(GxEPD2_290_T5(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEW029T5
// GxEPD2_BW<GxEPD2_290_T5, GxEPD2_290_T5::HEIGHT> display(GxEPD2_290_T5(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEW029T5 with special pinout
#endif

#ifdef EINKBOARD_WEACT_DEPG0213BN
#include <Digits_NotoSans_Bold46pt7b.h>
#include <NotoSans_SemiCondensed_Bold10pt7b.h>
const GFXfont SmallFont = NotoSans_SemiCondensed_Bold10pt7b;
const GFXfont BigFont = Digits_NotoSans_Bold46pt7b;
int displayWidth = 250;
int displayHeight = 122;

#include "bootlogo.h"  // Made with https://javl.github.io/image2cpp/
#include "icons.h"

GxEPD2_BW<CO2GadgetPanel213BN, CO2GadgetPanel213BN::HEIGHT> display(CO2GadgetPanel213BN(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // DEPG0213BN https://s.click.aliexpress.com/e/_DDvVZ4N
#endif

#ifdef EINKBOARD_WEACT_GDEH0154D67
#include <Digits_NotoSans_Bold38pt7b.h>
#include <NotoSans_SemiCondensed_Bold10pt7b.h>
const GFXfont SmallFont = NotoSans_SemiCondensed_Bold10pt7b;
const GFXfont BigFont = Digits_NotoSans_Bold38pt7b;
int displayWidth = 200;
int displayHeight = 200;

#include "bootlogo.h"  // Made with https://javl.github.io/image2cpp/
#include "icons.h"

GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(GxEPD2_154_D67(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEH0154D67 200x200, SSD1681 https://s.click.aliexpress.com/e/_DDvVZ4N
#endif

#ifdef EINKBOARD_WEACT_GxEPD2_290_BS
#include <Digits_NotoSans_Bold48pt7b.h>
#include <NotoSans_SemiCondensed_Bold10pt7b.h>
const GFXfont SmallFont = NotoSans_SemiCondensed_Bold10pt7b;
const GFXfont BigFont = Digits_NotoSans_Bold48pt7b;
int displayWidth = 200;
int displayHeight = 200;

#include "bootlogo.h"  // Made with https://javl.github.io/image2cpp/
#include "icons.h"

GxEPD2_BW<GxEPD2_290_BS, GxEPD2_290_BS::HEIGHT> display(GxEPD2_290_BS(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));  // GDEM029C90 As WeAct Studio 2.9" 296x128 E-Ink Display
#endif

// The same fonts on every panel, so that a screen looks the same on all those of its size
#if defined(EINKBOARDGDEW0213M21) || defined(EINKBOARDGDEM029T94)  // They already have the other one
#include <NotoSans_SemiCondensed_Bold10pt7b.h>
#else
#include <NotoSans_Bold6pt7b.h>
#endif

#define SCREEN_W ((int)decltype(display.epd2)::HEIGHT)  // The panel is rotated
#define SCREEN_H ((int)decltype(display.epd2)::WIDTH_VISIBLE)
#define SCREEN_MIN_FREE_HEAP 16000
#include "CO2_Gadget_ScreenFile.h"
#include "CO2_Gadget_ScreenStore.h"

// Define a structure for the locations of elements
struct ElementLocations {
    u_int16_t bifFontDigitsHeight;
    u_int16_t smallFontDigitsHeight;
    int32_t co2X;
    int32_t co2Y;
    int32_t co2W;
    int32_t co2H;
    int32_t tempXUnits;
    int32_t tempYUnits;
    int32_t tempXValue;
    int32_t tempYValue;
    int32_t tempWValue;
    int32_t tempHValue;
    int32_t humidityXIcon;
    int32_t humidityYUnits;
    int32_t humidityXValue;
    int32_t humidityYValue;
    int32_t humidityWValue;
    int32_t humidityHValue;
    int32_t co2XUnits;
    int32_t co2YUnits;

    int32_t batteryIconX;
    int32_t batteryIconY;
    int32_t batteryVoltageX;
    int32_t batteryVoltageY;
    int32_t wifiIconX;
    int32_t wifiIconY;
    int32_t mqttIconX;
    int32_t mqttIconY;
    int32_t bleIconX;
    int32_t bleIconY;
    int32_t bthomeIconX;
    int32_t bthomeIconY;
    int32_t espNowIconX;
    int32_t espNowIconY;
};

// Define an instance of the structure for the chosen resolution
ElementLocations elementPosition;

// Function to set element locations based on screen resolution
void setElementLocations() {
    int16_t tbx, tby;
    uint16_t tbw, tbh;

    // Get font sizes for text bounds
    display.setFont(&BigFont);
    display.getTextBounds("0000", 0, 0, &tbx, &tby, &tbw, &tbh);  // Set elementPosition.bifFontDigitsHeight to tbh and elementPosition.co2W to tbw for static assignment
    elementPosition.bifFontDigitsHeight = tbh;
    display.setFont(&SmallFont);
    display.getTextBounds("0000", 0, 0, &tbx, &tby, &tbw, &tbh);
    elementPosition.smallFontDigitsHeight = tbh;

    // Common positions for most displays
    elementPosition.co2X = 2;       // Left screen
    elementPosition.co2Y = 16 + 8;  // Center text in screen. 32 is the size of 16 + 16 pixels of upper and down icon lines
    elementPosition.co2W = display.width() - 16;
    elementPosition.co2H = (display.height() - 32);  // 32 is the size of 16 + 16 pixels of upper and down icon lines
    elementPosition.co2XUnits = 16;                  // Display is rotated so vertical orientation (swaped width & height)
    elementPosition.co2YUnits = display.width() - elementPosition.smallFontDigitsHeight - 4;

    elementPosition.tempXUnits = 0;  // down left corner
    elementPosition.tempYUnits = display.height() - 16;
    elementPosition.tempXValue = 16 + 4;  // down left corner iconTemp + 4px
    elementPosition.tempYValue = elementPosition.tempYUnits;
    elementPosition.tempWValue = 48;  // width of temp value box
    elementPosition.tempHValue = 16;

    elementPosition.humidityWValue = 40;
    elementPosition.humidityXIcon = display.width() - 16 - elementPosition.humidityWValue - 4;  // 4 pixels between iconHumidity and humidity
    elementPosition.humidityYUnits = display.height() - 16;
    elementPosition.humidityHValue = 16;
    elementPosition.humidityXValue = elementPosition.humidityXIcon + 16 + 4;  // 4 pixels between iconHumidity and humidity
    elementPosition.humidityYValue = elementPosition.humidityYUnits;

    elementPosition.batteryIconX = display.width() - 32;
    elementPosition.batteryIconY = 2;
    elementPosition.batteryVoltageX = display.width() - 92;
    elementPosition.batteryVoltageY = 0;

    elementPosition.bleIconX = 0;
    elementPosition.bleIconY = 0;
#ifdef SUPPORT_BTHOME_BLE
    elementPosition.bthomeIconX = 24;
    elementPosition.bthomeIconY = 0;
    elementPosition.wifiIconX = 48;
    elementPosition.wifiIconY = 0;
    elementPosition.mqttIconX = 72;
    elementPosition.mqttIconY = 0;
    elementPosition.espNowIconX = 96;
    elementPosition.espNowIconY = 0;
#else
    elementPosition.wifiIconX = 24;  // 16 pixels bleIcon + 8 pixels between icons
    elementPosition.wifiIconY = 0;
    elementPosition.mqttIconX = 48;  // 16 + 8 + 16 pixels wifiIcon + 8 pixels between icons
    elementPosition.mqttIconY = 0;
    elementPosition.espNowIconX = 72;  // 16 + 8 + 16 + 8 + 16 pixels mqttIcon + 8 pixels between icons
    elementPosition.espNowIconY = 0;
#endif
#if defined(EINKBOARDDEPG0213BN) || defined(EINKBOARDGDEM0213B74) || defined(EINKBOARDGDEM029T94)
    ;
#endif
#if defined(EINKBOARDGDEW0213M21)
    elementPosition.co2Y = 16 + 6;
#endif
#if defined(EINKBOARDEINKBOARD_WEACT_DEPG0213BN)
    ;
#endif
#if defined(EINKBOARD_WEACT_GDEH0154D67)
    elementPosition.co2Y = 16 + 4;                                                                        // Center text in screen. 32 is the size of 16 + 16 pixels of upper and down icon lines
    elementPosition.co2XUnits = ((display.width() / 4) + (elementPosition.bifFontDigitsHeight / 2) - 8);  // Display is rotated so vertical orientation (swaped width & height)
#endif
#if defined(EINKBOARD_WEACT_GxEPD2_290_BS)
    ;
#endif
}

void turnOffDisplay() {
    // Ignore for eInk displays
}

void displaySleep(bool value = true)  // https://github.com/Bodmer/TFT_eSPI/issues/715
{
    if (value) {
        display.epd2.setBusyCallback(nullptr);
        display.hibernate();
    } else {
        display.powerOff();
    }
    delay(10);  // Delay for shutdown time before another command can be sent.
}

// Function to set the display rotation
void setDisplayRotation(int rotation) {
    if (rotation == 1) {
        display.setRotation(displayReverse ? 3 : 1);
    } else if (rotation == 4) {
        display.setRotation(displayReverse ? 2 : 4);
    } else {
        display.setRotation(rotation); // Default behavior for other values
    }
    // shouldRedrawDisplay = true;
}

/**
 * Draws text on the display with alignment options.
 *
 * @param x The x-coordinate of the top-left corner of the bounding box.
 * @param y The y-coordinate of the top-left corner of the bounding box.
 * @param w The width of the bounding box.
 * @param h The height of the bounding box.
 * @param text The text to be displayed.
 * @param h_align The horizontal alignment of the text. Options: 'l' (left), 'c' (centered), 'r' (right). Default: 'c'.
 * @param v_align The vertical alignment of the text. Options: 'u' (upper), 'c' (centered), 'd' (down). Default: 'c'.
 */
void drawTextAligned(int16_t x, int16_t y, int16_t w, int16_t h, const String text, char h_align = 'c', char v_align = 'c') {
    int16_t tbx, tby;
    uint16_t tbw, tbh;
    uint16_t pos_x, pos_y;
    // Calculate text bounds
    display.getTextBounds(text, 0, 0, &tbx, &tby, &tbw, &tbh);

    switch (h_align) {
        case 'r':  // right
            pos_x = x + w - tbw;
            break;
        case 'c':  // centered
            pos_x = x + (w / 2) - (tbw / 2);
            break;
        case 'l':  // left
        default:
            pos_x = x;
            break;
    }
    switch (v_align) {
        case 'd':  // down
            pos_y = y + h;
            break;
        case 'c':  // centered
            pos_y = y + (h / 2) + (tbh / 2);
            break;
        case 'u':  // upper
        default:
            pos_y = y + tbh;
            break;
    }
    // Display text
    display.setCursor(pos_x, pos_y);
    display.print(text);
}

void displaySplashScreen(bool fullRefresh = false) {
    uint16_t LogoWidth = 180;
    uint16_t LogoHeight = 45;
    uint16_t LogoX = (display.width() - LogoWidth) / 2;
    uint16_t LogoY = (display.height() - LogoHeight) / 2;
    if (fullRefresh) {
        display.setFullWindow();  // Activate full screen refresh
        display.firstPage();      // Clear screen
        do {
            display.fillScreen(GxEPD_WHITE);
            display.drawInvertedBitmap(LogoX + 4, LogoY, Logo180x45, LogoWidth, LogoHeight, GxEPD_BLACK);
        } while (display.nextPage());  // Do full refresh
    } else {
        display.setPartialWindow(0, 0, display.width(), display.height());  // Enable partial refresh
        display.fillRect(0, 0, display.width(), display.height(), GxEPD_WHITE);
        display.drawInvertedBitmap(LogoX + 4, LogoY, Logo180x45, LogoWidth, LogoHeight, GxEPD_BLACK);
#ifdef DEBUG_EINK
        drawTextAligned(0, 0, display.width(), elementPosition.smallFontDigitsHeight + 8, "v" + String(CO2_GADGET_VERSION) + "." + String(CO2_GADGET_REV), 'c', 'u');
        Serial.println("-->[EINK] Text drawn at: " + String(0) + ", " + String(LogoY + LogoHeight / 2 + 8) + " with width: " + String(display.width()) + " and height: " + String(elementPosition.smallFontDigitsHeight + 8) + " in: " + __func__ + "()");
        drawTextAligned(0, elementPosition.smallFontDigitsHeight + 8, display.width(), elementPosition.smallFontDigitsHeight + 8, String(FLAVOUR), 'c', 'u');
        Serial.println("-->[EINK] Text drawn at: " + String(0) + ", " + String(LogoY - LogoHeight / 2 - 8) + " with width: " + String(display.width()) + " and height: " + String(elementPosition.smallFontDigitsHeight + 8) + " in: " + __func__ + "()");
#endif
        drawTextAligned(0, display.height() - elementPosition.smallFontDigitsHeight - 8, display.width(), elementPosition.smallFontDigitsHeight + 8, String("https://emariete.com/co2"), 'c', 'u');
        display.displayWindow(0, 0, display.width(), display.height());  // Partial update
    }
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

// busyCallbackDeepSleep function called during waiting for BUSY to end, to light sleep or service other tasks
void busyCallbackDeepSleep(const void* p) {
#ifdef DEBUG_EINK
    // Serial.println("Serial.println("[EINK] busyCallbackDeepSleep light sleep");
#endif
    esp_sleep_enable_timer_wakeup(0.2 * 1000000);  // 0.2 seconds
    Serial.flush();
#ifdef TIMEDEBUG
    timerLightSleep.resume();
#endif
    esp_light_sleep_start();
#ifdef TIMEDEBUG
    timerLightSleep.pause();
#endif
}

static bool einkDisplayUpdateInProgress = false;
static bool einkDisplayUpdateFromDeepSleep = false;

// Partial refreshes leave a residue that only a full refresh removes. Low power mode has its own counter:
// deepSleepData.cyclesLeftToRedrawDisplay
#ifndef EINK_FULL_REFRESH_EVERY
#define EINK_FULL_REFRESH_EVERY 30
#endif
static uint16_t einkPartialRefreshes = 0;

// GxEPD2 advises to turn off the panel driving voltages, as the image fades over time with them on. Only done where it
// has been tested: with the waveforms of the library, turning them off after every partial refresh can fade it more.
void powerOffPanel() {
#ifdef EINK_PANEL_213BN
    display.powerOff();
#endif
}

// Sends the buffer to the panel
void refreshPanel(bool fullRefresh) {
    einkDisplayUpdateInProgress = true;
    if (fullRefresh) {
        display.display();  // Also turns off the panel driving voltages
        einkPartialRefreshes = 0;
    } else {
        display.display(true);
        powerOffPanel();
        ++einkPartialRefreshes;
    }
    einkDisplayUpdateInProgress = false;
}

void busyCallbackHighPerformance(const void* p) {
#ifdef DEBUG_EINK
    // Serial.println("[EINK] busyCallbackHighPerformance light sleep");
#endif
    if (einkDisplayUpdateInProgress) return;
    menuLoop();
}

void setDisplayReverse(bool reverse) {
    if (reverse) {
        Serial.printf("-->[EINK] Set display reverse\n");
        setDisplayRotation(3);
    } else {
        Serial.printf("-->[EINK] Set display normal\n");
        setDisplayRotation(1);
    }
    shouldRedrawDisplay = true;
}

// Partial refreshes need the previous image, that the panel keeps in its memory. Some modules (Waveshare) lose it if the
// reset pin floats during deep sleep, and the changed digits come out speckled. gpio_deep_sleep_hold_en() already holds
// the digital pins, but not the RTC ones.
void holdPanelResetPin() {
    if (!rtc_gpio_is_valid_gpio((gpio_num_t)EPD_RST)) return;
    pinMode(EPD_RST, OUTPUT);
    digitalWrite(EPD_RST, HIGH);
    gpio_hold_en((gpio_num_t)EPD_RST);
}

// Must be called before display.init(), which resets the panel
void releasePanelResetPin() {
    if (!rtc_gpio_is_valid_gpio((gpio_num_t)EPD_RST)) return;
    pinMode(EPD_RST, OUTPUT);
    digitalWrite(EPD_RST, HIGH);
    gpio_hold_dis((gpio_num_t)EPD_RST);
}

void initDisplayFromDeepSleep(bool forceRedraw = false) {
    RTC_DATA_ATTR static bool firstBoot = true;
    releasePanelResetPin();
    SPI.begin(EPD_SCLK, EPD_MISO, EPD_MOSI);
    display.epd2.setBusyCallback(busyCallbackDeepSleep);  // register callback to be called during BUSY active time
    if (firstBoot) {
        forceRedraw = true;
        display.init(115200, true, RESETDURATION, false);
        firstBoot = false;
    } else {
        display.init(115200, false, RESETDURATION, false);
    }

    // Set default options to draw
    setDisplayRotation(1);
    // display.setRotation(1);
    display.setFont(&SmallFont);
    display.setTextColor(GxEPD_BLACK);
    setElementLocations();
#ifdef SUPPORT_SCREEN_FILES
    restoreKeptScreens();
#endif
    // display.setFullWindow();
    // display.setPartialWindow(0, 0, display.width(), display.height());
#ifdef DEBUG_EINK
    // Serial.println("-->[EINK] Width: " + String(display.width()) + ", Height: " + String(display.height()));
#endif

    // Each deepSleepData.redrawDisplayEveryCycles boots do a full screen refresh
    if (forceRedraw) {
        // display.fillScreen(GxEPD_WHITE);
        // display.display();
        // drawMainScreen(false);
        // deepSleepData.cyclesLeftToRedrawDisplay = deepSleepData.redrawDisplayEveryCycles;
#ifdef DEBUG_EINK
        Serial.print("-->[EINK] Initializing display from deep sleep with full refresh from: ");
        Serial.println(__func__);
#endif
    } else {
#ifdef DEBUG_EINK
        Serial.print("-->[EINK] Initializing display from deep sleep with partial refresh from: ");
        Serial.println(__func__);
#endif
        // display.setPartialWindow(0, 0, display.width(), display.height());
        // display.fillRect(20, 45, display.width() - 40, display.height() - 40, GxEPD_WHITE);
        // display.fillRect(0, 0, display.width(), display.height(), GxEPD_WHITE);
        // display.displayWindow(0, 0, display.width(), display.height());
        // drawMainScreen(false);
    }
}

static constexpr uint32_t EINK_SPLASH_HOLD_MS = 7000;
static uint32_t einkSplashShownMs = 0;
static bool einkSplashHolding = false;

void initDisplay(bool fastMode = false) {
#ifdef DEBUG_EINK
    if (fastMode) {
        Serial.print("-->[EINK] Initializing display in fast mode from: ");
        Serial.println(__func__);
    } else {
        Serial.print("-->[EINK] Initializing display in normal mode from: ");
        Serial.println(__func__);
    }
#endif
    display.epd2.setBusyCallback(busyCallbackHighPerformance);  // register callback to be called during BUSY active time (attend menu)
    releasePanelResetPin();
    SPI.begin(EPD_SCLK, EPD_MISO, EPD_MOSI);

    // display.init(115200, true, RESETDURATION, false);
    display.init(115200, !fastMode, RESETDURATION, false);

#ifdef DEBUG_EINK
    int a = SCK, b = EPD_MISO, c = MOSI, d = SS, e = EPD_DC, f = EPD_RST, g = EPD_BUSY;
    Serial.println("-->[EINK] SPI pins: SCK: " + String(a) + ", MISO: " + String(b) + ", MOSI: " + String(c) + ", SS: " + String(d) + ", DC: " + String(e) + ", RST: " + String(f) + ", BUSY: " + String(g));
    Serial.println("-->[EINK] Display hasPartialUpdate " + String(display.epd2.hasPartialUpdate));
    Serial.println("-->[EINK] Display hasFastPartialUpdate " + String(display.epd2.hasFastPartialUpdate));
#endif

    // Set default options to draw
    setDisplayRotation(1);
    display.setFont(&SmallFont);
    display.setTextColor(GxEPD_BLACK);
    // display.setFullWindow();
    // display.setPartialWindow(0, 0, display.width(), display.height());
    setElementLocations();
    einkSplashHolding = !fastMode && esp_reset_reason() != ESP_RST_DEEPSLEEP;
    displaySplashScreen();
    einkSplashShownMs = millis();  // Count from the end of the panel refresh.
#ifdef SUPPORT_SCREEN_FILES
    if (fastMode) {
        restoreKeptScreens();
    } else {
        findInstalledScreens();
    }
#endif
}

typedef uint16_t MonoColor;
#define MONO_BLACK GxEPD_BLACK
#define MONO_WHITE GxEPD_WHITE

MonoColor getOppositeColor(MonoColor color);  // CO2_Gadget_ScreenMono.h
MonoColor iconColor = GxEPD_BLACK;            // Of the icons that are being drawn

void showBatteryIcon(int32_t posX, int32_t posY, bool forceRedraw) {
    publishMQTTLogData("-->[EINK] Battery Level: " + String(batteryLevel) + "%   Battery voltage: " + String(batteryVoltage) + "V");
    display.fillRect(posX, posY, 32, 16, getOppositeColor(iconColor));
    if (!displayShowBattery) return;
    if (workingOnExternalPower) {
        // display.drawRoundRect(posX + 8, posY, 16 + 6, 16 + 6, 2, GxEPD_BLACK);
        display.drawBitmap(posX + 16, posY, iconUSB, 16, 16, getOppositeColor(iconColor), iconColor);
    } else {
        display.fillRect(posX, posY + 4, 2, 6, iconColor);
        display.drawRoundRect(posX + 2, posY, 27, 14, 3, iconColor);  // Battery outter rectangle
        if (batteryLevel > 80) {
            display.fillRect(posX + 6, posY + 2, 4, 10, iconColor);
        }
        if (batteryLevel > 60) {
            display.fillRect(posX + 11, posY + 2, 4, 10, iconColor);
        }
        if (batteryLevel > 40) {
            display.fillRect(posX + 16, posY + 2, 4, 10, iconColor);
        }
        if (batteryLevel > 20) {
            display.fillRect(posX + 21, posY + 2, 4, 10, iconColor);
        }
    }
}

void showCO2(uint16_t co2, int32_t posX, int32_t posY, bool forceRedraw) {
    RTC_DATA_ATTR static uint16_t oldCO2Value = 0;
    if (!forceRedraw && (co2 == oldCO2Value)) return;
    if ((co2 == 0) || (co2 > 9999)) return;

    setDisplayRotation(1);
    display.setPartialWindow(0, 0, display.width(), display.height());

    display.fillRoundRect(0, elementPosition.co2Y, display.width(), elementPosition.bifFontDigitsHeight + 10, 6, GxEPD_WHITE);  // 10 = 2px for top and bottom rectangle borders + 8px for top and bottom margin
    display.drawRoundRect(0, elementPosition.co2Y, display.width(), elementPosition.bifFontDigitsHeight + 10, 6, GxEPD_BLACK);

    setDisplayRotation(4);
    display.setFont(&SmallFont);
    drawTextAligned(elementPosition.co2XUnits, elementPosition.co2YUnits, elementPosition.co2H - 5, elementPosition.smallFontDigitsHeight + 3, "PPM", 'c', 'b');

    setDisplayRotation(1);
    display.setFont(&BigFont);
    display.setTextColor(GxEPD_BLACK);
    drawTextAligned(elementPosition.co2X, elementPosition.co2Y + 2, elementPosition.co2W, elementPosition.bifFontDigitsHeight, String(co2), 'c', 'b');
#ifdef DEBUG_EINK
    Serial.println("-->[EINK] CO2 value width: " + String(elementPosition.co2W) + " and height: " + String(elementPosition.co2H) + " in: " + __func__);
#endif
    oldCO2Value = co2;
}

void showHumidity(float hum, int32_t posX, int32_t posY, bool forceRedraw) {
    RTC_DATA_ATTR static float oldHumiValue = -200;
    if (!displayShowHumidity) return;
    String humidityStr;
    if (!forceRedraw && (hum == oldHumiValue)) return;
    if ((hum == 0) && (temp == 0)) return;
    setDisplayRotation(1);
    display.setPartialWindow(0, 0, display.width(), display.height());
    display.drawBitmap(elementPosition.humidityXIcon, elementPosition.humidityYUnits, iconHumidityBW, 16, 16, GxEPD_BLACK);
    display.fillRect(elementPosition.humidityXValue, elementPosition.humidityYValue, elementPosition.humidityWValue, elementPosition.humidityHValue, GxEPD_WHITE);  // Clear previous humidity value
    display.setFont(&SmallFont);
    display.setTextColor(GxEPD_BLACK);
    humidityStr = String(int(hum)) + "%";
    drawTextAligned(elementPosition.humidityXValue, elementPosition.humidityYValue, elementPosition.humidityWValue, elementPosition.humidityHValue, humidityStr, 'l', 'c');
#ifdef DEBUG_EINK
    Serial.println("-->[EINK] Drawn humidity value: " + humidityStr + " at: " + String(posX) + ", " + String(posY) + " with width: " + String(elementPosition.humidityWValue) + " and height: " + String(elementPosition.humidityHValue) + " in: " + __func__);
#endif
    oldHumiValue = hum;
}

void showTemperature(float temp, int32_t posX, int32_t posY, bool forceRedraw) {
    RTC_DATA_ATTR static float oldTempValue = -200;
    if (!displayShowTemperature) return;
    String tempStr;
    if (!forceRedraw && (temp == oldTempValue)) return;
    if ((temp == 0) && (hum == 0)) return;
    setDisplayRotation(1);
    display.setPartialWindow(0, 0, display.width(), display.height());
    display.drawBitmap(elementPosition.tempXUnits, elementPosition.tempYUnits, iconTempBW, 16, 16, GxEPD_BLACK);
    display.fillRect(elementPosition.tempXValue, elementPosition.tempYValue, elementPosition.tempWValue, elementPosition.tempHValue, GxEPD_WHITE);  // Clear previous temperature value
    display.setFont(&SmallFont);
    display.setTextColor(GxEPD_BLACK);
    if (showFahrenheit) {
        tempStr = String(tempFahrenheit, 1) + "F";
    } else {
        tempStr = String(temp, 1) + "C";
    }
    drawTextAligned(elementPosition.tempXValue, elementPosition.tempYValue, elementPosition.tempWValue, elementPosition.tempHValue, tempStr, 'l', 'c');
#ifdef DEBUG_EINK
    Serial.println("-->[EINK] Drawn temperature value: " + tempStr + " at: " + String(posX) + ", " + String(posY) + " with width: " + String(elementPosition.humidityWValue) + " and height: " + String(elementPosition.humidityHValue) + " in: " + __func__);
#endif
    oldTempValue = temp;
}

void showBLEIcon(int32_t posX, int32_t posY, bool forceRedraw) {
    //    display.fillRect(posX, posY, 16+6, 16+6, GxEPD_WHITE);
    //    display.drawRoundRect(posX, posY, 16 + 6, 16 + 6, 2, GxEPD_BLACK);
    if (!displayShowStatusIcons) return;
    bool bleStatusActive = enableBLE && activeBLE;
#ifdef SUPPORT_LOW_POWER
    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) && !interactiveMode) {
        bleStatusActive = deepSleepData.activeBLEOnWake && enableBLE && activeBLE;
    }
#endif
    if (!bleStatusActive) return;

    display.drawBitmap(posX, posY, iconBluetoothBW, 16, 16, iconColor);
}

void showBTHomeIcon(int32_t posX, int32_t posY, bool forceRedraw) {
    if (!displayShowStatusIcons) return;
#ifdef SUPPORT_BTHOME_BLE
    bool bthomeStatusActive = enableBLE && activeBTHome;
#ifdef SUPPORT_LOW_POWER
    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) && !interactiveMode) {
        bthomeStatusActive = deepSleepData.activeBLEOnWake && enableBLE && activeBTHome;
    }
#endif
    if (!bthomeStatusActive) return;

    display.drawInvertedBitmap(posX, posY, iconBTHome, 16, 16, iconColor);
#endif
}

void showWiFiIcon(int32_t posX, int32_t posY, bool forceRedraw) {
    if (!displayShowStatusIcons) return;
    bool wifiStatusActive = activeWIFI;
#ifdef SUPPORT_LOW_POWER
    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) && !interactiveMode) {
        wifiStatusActive = deepSleepData.activeWifiOnWake;
    }
#endif
    if (!wifiStatusActive) return;

#ifdef SUPPORT_CAPTIVE_PORTAL
    // If captivePortalActive = true; draw a filled circle instead of the WiFi icon.  If forceCaptivePortalActive is also true, draw a non filled circle
    if (captivePortalActive) {
        if (forceCaptivePortalActive) {
            display.drawCircle(posX + 8, posY + 8, 6, iconColor);
        } else {
            display.fillCircle(posX + 8, posY + 8, 6, iconColor);
        }
        return;
    }
#endif
    int16_t rssi = getWiFiRSSIForStatus();
    if (troubledWIFI) {
        display.drawBitmap(posX, posY, iconWiFi, 16, 16, iconColor);
        return;
    }
    if (deepSleepData.lastWifiRSSIValid) {
        int16_t signalStrength = abs(rssi);
        if (signalStrength < 60)
            display.drawInvertedBitmap(posX, posY, iconWiFi, 16, 16, iconColor);
        else if (signalStrength < 70)
            display.drawInvertedBitmap(posX, posY, iconWiFiMed, 16, 16, iconColor);
        else if (signalStrength < 80)
            display.drawInvertedBitmap(posX, posY, iconWiFiMed, 16, 16, iconColor);
        else
            display.drawInvertedBitmap(posX, posY, iconWiFiLow, 16, 16, iconColor);
    } else {
        display.drawInvertedBitmap(posX, posY, iconWiFiLow, 16, 16, iconColor);
    }
}

void showMQTTIcon(int32_t posX, int32_t posY, bool forceRedraw) {
    if (!displayShowStatusIcons) return;
#ifdef SUPPORT_MQTT
    bool mqttStatusActive = activeMQTT;
#ifdef SUPPORT_LOW_POWER
    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) && !interactiveMode) {
        mqttStatusActive = deepSleepData.sendMQTTOnWake;
    }
#endif
    if (!mqttStatusActive) return;

    if (troubledMQTT) {
        display.drawBitmap(posX, posY, iconMQTT, 16, 16, iconColor);
    } else {
        display.drawInvertedBitmap(posX, posY, iconMQTT, 16, 16, iconColor);
    }
#endif
}

void showEspNowIcon(int32_t posX, int32_t posY, bool forceRedraw) {
    if (!displayShowStatusIcons) return;
#ifdef SUPPORT_ESPNOW
    bool espNowStatusActive = activeESPNOW;
#ifdef SUPPORT_LOW_POWER
    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) && !interactiveMode) {
        espNowStatusActive = deepSleepData.sendESPNowOnWake;
    }
#endif
    if (!espNowStatusActive) return;

    if (troubledESPNOW) {
        display.drawBitmap(posX, posY, iconEspNow, 16, 16, iconColor);
        return;
    }
    display.drawInvertedBitmap(posX, posY, iconEspNow, 16, 16, iconColor);
#endif
}

void clearStatusIconArea() {
    int32_t clearWidth = elementPosition.espNowIconX + 16;
    display.fillRect(0, 0, clearWidth, 16, GxEPD_WHITE);
}

void testRedrawValues(bool randomNumbers = false) {
    static String textToDraw = "1234";
    static String textDrawn = "1234";
    static uint64_t lastTimeDrawn = 0;

    if (millis() - lastTimeDrawn < 5000) {
        return;
    }

    display.setPartialWindow(0, 0, display.width(), display.height());

    display.setTextColor(GxEPD_WHITE);
    display.setFont(&BigFont);
    display.setTextSize(1);
    display.setCursor(10, 100);
    display.print(textDrawn);
    display.setFont(&SmallFont);

    if (randomNumbers) textToDraw = String(random(400, 2000));
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&BigFont);
    display.setTextSize(1);
    lastTimeDrawn = millis();
}

// Takes over the screen during a calibration, and without readings. Sets forceRedraw when the readings must come back.
bool showCalibrationNotice(bool &forceRedraw) {
    static String shown;
    String line1, line2, line3;
    if (!getCalibrationNotice(line1, line2, line3, false)) {
        if (shown.length()) forceRedraw = true;
        shown = "";
        return false;
    }
    if (!forceRedraw && (shown == line1 + line2 + line3)) return true;
    shown = line1 + line2 + line3;
    einkDisplayUpdateInProgress = true;
    display.setPartialWindow(0, 0, display.width(), display.height());
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        display.setTextColor(GxEPD_BLACK);
        display.setFont(&SmallFont);
        int16_t third = display.height() / 3;
        drawTextAligned(0, 0, display.width(), third, line1);
        drawTextAligned(0, third, display.width(), third, line2);
        drawTextAligned(0, 2 * third, display.width(), third, line3);
    } while (display.nextPage());
    powerOffPanel();
    einkDisplayUpdateInProgress = false;
    return true;
}

static bool holdEinkSplash(bool &forceRedraw) {
    if (!einkSplashHolding) return false;
    if (millis() - einkSplashShownMs < EINK_SPLASH_HOLD_MS) return true;
    einkSplashHolding = false;
    forceRedraw = true;  // Replace the logo even if display thresholds would skip the update.
    return false;
}

// Drawing for CO2_Gadget_ScreenMono.h
const GFXfont *const monoFonts[] = {&NotoSans_SemiCondensed_Bold10pt7b, &BigFont, &NotoSans_Bold6pt7b};  // By ScreenFont
#if defined(EINKBOARDGDEM029T94) || defined(EINKBOARD_WEACT_GxEPD2_290_BS)
#define MONO_BIG_HEIGHT 69
#define MONO_BIG_DIGIT_WIDTH 54
#elif defined(EINKBOARDGDEW0213M21) || defined(EINKBOARD_WEACT_GDEH0154D67)
#define MONO_BIG_HEIGHT 55
#define MONO_BIG_DIGIT_WIDTH 43
#else
#define MONO_BIG_HEIGHT 66
#define MONO_BIG_DIGIT_WIDTH 52
#endif
#define MONO_BIG_MARGIN 5  // Around a value drawn inverted
const uint8_t monoFontAscent[] = {14, MONO_BIG_HEIGHT, 9};
const uint8_t monoFontHeight[] = {18, MONO_BIG_HEIGHT, 12};
#define MONO_DEGREE_WIDTH 6  // The fonts do not have the degree sign: it is drawn as a circle

void drawMonoRect(int16_t x, int16_t y, int16_t width, int16_t height, uint8_t radius, bool fill, MonoColor color) {
    if (fill) {
        display.fillRoundRect(x, y, width, height, radius, color);
    } else {
        display.drawRoundRect(x, y, width, height, radius, color);
    }
}

void drawMonoLine(int16_t x, int16_t y, int16_t x2, int16_t y2, MonoColor color) {
    display.drawLine(x, y, x2, y2, color);
}

int16_t getMonoCharWidth(char character, uint8_t font) {
    const GFXfont *gfxFont = monoFonts[font];
    return ((character < gfxFont->first) || (character > gfxFont->last)) ? 0 : gfxFont->glyph[character - gfxFont->first].xAdvance;
}

int16_t getMonoTextWidth(const String &text, uint8_t font) {
    int16_t width = 0;
    for (const char character : text) width += (character == '\xB0') ? MONO_DEGREE_WIDTH : getMonoCharWidth(character, font);
    return width;
}

void drawMonoText(int16_t x, int16_t y, const String &text, uint8_t font, MonoColor color) {
    display.setFont(monoFonts[font]);
    for (const char character : text) {
        if (character == '\xB0') {  // After \xC2, that takes no room
            display.drawCircle(x + 2, y + 2, 2, color);
            x += MONO_DEGREE_WIDTH;
        } else if (const int16_t width = getMonoCharWidth(character, font)) {
            display.drawChar(x, y + monoFontAscent[font] - 1, character, color, color, 1);
            x += width;
        }
    }
}

void drawMonoDigit(int16_t x, int16_t y, char digit, MonoColor color) {
    display.setFont(&BigFont);
    display.drawChar(x, y + MONO_BIG_HEIGHT - 1, digit, color, color, 1);
}

void drawMonoIcon(int16_t x, int16_t y, uint8_t measurement, MonoColor color) {
    display.drawBitmap(x, y, (measurement == MEASUREMENT_TEMPERATURE) ? iconTempBW : iconHumidityBW, 16, 16, color);
}

void drawMonoBattery(int16_t x, int16_t y, MonoColor color) {
    iconColor = color;
    showBatteryIcon(x, y, true);
}

// In the same order and distances as on the main screen
void drawMonoStatusIcons(int16_t x, int16_t y, MonoColor color) {
    iconColor = color;
    showBLEIcon(x + elementPosition.bleIconX, y, true);
#ifdef SUPPORT_BTHOME_BLE
    showBTHomeIcon(x + elementPosition.bthomeIconX, y, true);
#endif
    showWiFiIcon(x + elementPosition.wifiIconX, y, true);
    showMQTTIcon(x + elementPosition.mqttIconX, y, true);
    showEspNowIcon(x + elementPosition.espNowIconX, y, true);
}

// Built-in screens. Same layout as the main one: icons at the top, a big value and the other ones at the bottom
#define MONO_BIG_Y (16 + (SCREEN_H - 36 - MONO_BIG_HEIGHT) / 2)
constexpr int16_t MONO_BOTTOM_SMALL_Y = SCREEN_H - 20;
constexpr uint8_t MONO_BOTTOM_FONT = (SCREEN_W < 250) ? FONT_ROLE_MINI : FONT_ROLE_SMALL;  // Of the particles screen, that has more texts
constexpr int16_t MONO_BOTTOM_Y = (SCREEN_W < 250) ? SCREEN_H - 14 : MONO_BOTTOM_SMALL_Y;
// Four digits drawn inverted leave no room for "ug/m3" at their right: it goes below, or in two lines
constexpr bool MONO_UNITS_BELOW = (SCREEN_H >= 200);
constexpr bool MONO_UNITS_SPLIT = !MONO_UNITS_BELOW && (SCREEN_W < 296);
constexpr int16_t MONO_PM25_X = MONO_UNITS_BELOW ? SCREEN_W / 2 : MONO_UNITS_SPLIT ? MONO_BIG_DIGIT_WIDTH * 2 + MONO_BIG_MARGIN : (SCREEN_W - 36) / 2;
constexpr int16_t MONO_UNITS_Y = MONO_BIG_Y + MONO_BIG_HEIGHT + (MONO_UNITS_BELOW ? 13 : -9);

// type, x, y, x2 (position of the text), y2, color, source, font, align, autoColor, fill, units, icon, radius
const ScreenItem monoClimateItems[] = {
    {ITEM_STATUS_ICONS, 0, 0, 0, 0, 0, MEASUREMENT_NONE, 0, 0, 1, 0, 0, 0, 0},
    {ITEM_BATTERY_ICON, SCREEN_W - 32, 2, 0, 0, 0, MEASUREMENT_NONE, 0, 0, 1, 0, 0, 0, 0},
    {ITEM_VALUE, (SCREEN_W - 24) / 2, MONO_BIG_Y, 0, 0, 0, MEASUREMENT_TEMPERATURE, FONT_ROLE_BIG, 1, 1, 0, 0, 0, 0},
    {ITEM_UNITS, SCREEN_W - 4, MONO_BIG_Y, 0, 0, 0, MEASUREMENT_TEMPERATURE, FONT_ROLE_SMALL, 2, 1, 0, 0, 0, 0},
    {ITEM_VALUE, 4, MONO_BOTTOM_SMALL_Y, 0, 0, 0, MEASUREMENT_CO2, FONT_ROLE_SMALL, 0, 1, 0, 1, 0, 0},
    {ITEM_VALUE, SCREEN_W - 4, MONO_BOTTOM_SMALL_Y, 0, 0, 0, MEASUREMENT_HUMIDITY, FONT_ROLE_SMALL, 2, 1, 0, 1, 1, 0}};
const ScreenItem monoParticlesItems[] = {
    {ITEM_STATUS_ICONS, 0, 0, 0, 0, 0, MEASUREMENT_NONE, 0, 0, 1, 0, 0, 0, 0},
    {ITEM_BATTERY_ICON, SCREEN_W - 32, 2, 0, 0, 0, MEASUREMENT_NONE, 0, 0, 1, 0, 0, 0, 0},
    {ITEM_TEXT, (112 + SCREEN_W - 32) / 2, 2, 1, 0, 0, MEASUREMENT_NONE, MONO_BOTTOM_FONT, 1, 1, 0, 0, 0, 0},
    {ITEM_VALUE, MONO_PM25_X, MONO_BIG_Y, 0, 0, 0, MEASUREMENT_PM25, FONT_ROLE_BIG, 1, 1, 0, 0, 0, 0},
    {ITEM_TEXT, MONO_UNITS_BELOW ? SCREEN_W / 2 : SCREEN_W - 4, MONO_UNITS_Y, MONO_UNITS_SPLIT ? 17 : 7, 0, 0, MEASUREMENT_NONE, FONT_ROLE_MINI, MONO_UNITS_BELOW ? 1 : 2, 1, 0, 0, 0, 0},
    {ITEM_TEXT, SCREEN_W - 4, MONO_UNITS_Y - 13, MONO_UNITS_SPLIT ? 13 : 0, 0, 0, MEASUREMENT_NONE, FONT_ROLE_MINI, 2, 1, 0, 0, 0, 0},
    {ITEM_VALUE, 4, MONO_BOTTOM_Y, 0, 0, 0, MEASUREMENT_TEMPERATURE, MONO_BOTTOM_FONT, 0, 1, 0, 1, 1, 0},
    {ITEM_VALUE, SCREEN_W / 2 + 4, MONO_BOTTOM_Y, 0, 0, 0, MEASUREMENT_CO2, MONO_BOTTOM_FONT, 1, 1, 0, 1, 0, 0},
    {ITEM_VALUE, SCREEN_W - 4, MONO_BOTTOM_Y, 0, 0, 0, MEASUREMENT_HUMIDITY, MONO_BOTTOM_FONT, 2, 1, 0, 1, 1, 0}};
const ScreenItem monoSummaryItems[] = {
    {ITEM_STATUS_ICONS, 0, 0, 0, 0, 0, MEASUREMENT_NONE, 0, 0, 1, 0, 0, 0, 0},
    {ITEM_BATTERY_ICON, SCREEN_W - 32, 2, 0, 0, 0, MEASUREMENT_NONE, 0, 0, 1, 0, 0, 0, 0},
    {ITEM_SUMMARY, 0, 19, 0, 0, 0, MEASUREMENT_NONE, 0, 0, 1, 0, 0, 0, 0}};
const char monoTexts[] = "\0PM2.5\0ug/m3\0ug/\0m3";
#define MONO_SCREEN(items) {items, sizeof(items) / sizeof(items[0]), GxEPD_WHITE, monoTexts}
const ScreenTemplate monoClimateScreen = MONO_SCREEN(monoClimateItems);
const ScreenTemplate monoParticlesScreen = MONO_SCREEN(monoParticlesItems);
const ScreenTemplate monoSummaryScreen = MONO_SCREEN(monoSummaryItems);

#include "CO2_Gadget_ScreenMono.h"

// Draws the main screen in the buffer
void drawEinkMainScreen() {
    const bool drawAllElements = true;
    showCO2(co2, elementPosition.co2X, elementPosition.co2Y, drawAllElements);
    showTemperature(temp, elementPosition.tempXValue, elementPosition.tempYValue, drawAllElements);
    showHumidity(hum, elementPosition.humidityXValue, elementPosition.humidityYValue, drawAllElements);
    iconColor = GxEPD_BLACK;
    showBatteryIcon(elementPosition.batteryIconX, elementPosition.batteryIconY, true);
    clearStatusIconArea();
    showWiFiIcon(elementPosition.wifiIconX, elementPosition.wifiIconY, drawAllElements);
    showMQTTIcon(elementPosition.mqttIconX, elementPosition.mqttIconY, drawAllElements);
    showBLEIcon(elementPosition.bleIconX, elementPosition.bleIconY, drawAllElements);
#ifdef SUPPORT_BTHOME_BLE
    showBTHomeIcon(elementPosition.bthomeIconX, elementPosition.bthomeIconY, drawAllElements);
#endif
    showEspNowIcon(elementPosition.espNowIconX, elementPosition.espNowIconY, drawAllElements);
}

// The current screen. The main one only shows the CO2: without its sensor, the particles
uint8_t getEinkScreen() {
    const uint8_t screen = getCurrentScreen();
    return ((screen == SCREEN_MAIN) && !isMeasurementAvailable(MEASUREMENT_CO2) && isScreenAvailable(SCREEN_PARTICLES)) ? (uint8_t)SCREEN_PARTICLES : screen;
}

// The carousel and the changes in the settings use a full refresh, that leaves no remains of the previous screen. The
// buttons use a partial one, that is faster and does not flash
void displayShowValues(bool forceRedraw = false) {
#ifdef EINKBOARDGDEM0213B74
    const uint32_t minMillis = 10000;
#else
    const uint32_t minMillis = 15000;
#endif
    static uint32_t lastDisplayUpdate = 0;
    RTC_DATA_ATTR static uint8_t shownScreen = SCREEN_MAIN;  // The image stays during a deep sleep
    if (einkDisplayUpdateInProgress) return;
    if (isDownloadingBLE) return;  // Do not update display while downloading BLE data to MyAmbiance
    if (holdEinkSplash(forceRedraw)) return;
    endRequestedScreen();
    if (showCalibrationNotice(forceRedraw)) {
        carouselMillis = getCarouselMillis();
        return;
    }
    if (updateCarousel()) forceRedraw = true;
    const uint8_t screen = getEinkScreen();
    const bool isNewScreen = (screen != shownScreen);
    const bool isOldChart = isMonoChartOld(screen) && (millis() - lastDisplayUpdate >= SCREEN_SECONDS * 1000UL);
    if (forceRedraw || isNewScreen || isOldChart) {
        thresholdsManager.updatePreviousValues(DISPLAY_SHOW, co2, temp, hum);
    } else if (screen == SCREEN_MAIN) {  // Without the particles
        if (!thresholdsManager.evaluateThresholds(DISPLAY_SHOW, co2, temp, hum)) return;
    } else if (!passesThresholds(DISPLAY_SHOW)) {
        return;
    }
    if (redrawDisplayOnNextLoop) {
        shouldRedrawDisplay = true;
        redrawDisplayOnNextLoop = false;
    }
    if (shouldRedrawDisplay) {
        forceRedraw = true;
        shouldRedrawDisplay = false;
    }
    if (!forceRedraw && !isNewScreen) {
        if (!einkDisplayUpdateFromDeepSleep && (millis() - lastDisplayUpdate < minMillis)) return;
        if ((co2 == 0) && isMeasurementAvailable(MEASUREMENT_CO2)) return;
    }

    lastDisplayUpdate = millis();
    shownScreen = screen;

#ifdef TIMEDEBUG
    timer.start();
#endif

    if (deepSleepData.cyclesLeftToRedrawDisplay == 0) {
        deepSleepData.cyclesLeftToRedrawDisplay = deepSleepData.redrawDisplayEveryCycles;
        forceRedraw = true;
#ifdef DEBUG_EINK
        Serial.println("-->[EINK] Forcing full refresh of display");
#endif
    }

    if (einkPartialRefreshes >= EINK_FULL_REFRESH_EVERY) forceRedraw = true;

    if (forceRedraw) {
#ifdef EINKBOARDGDEM0213B74
        display.fillScreen(GxEPD_WHITE);
        display.clearScreen(GxEPD_WHITE);
#else
        display.setFullWindow();
        display.fillScreen(GxEPD_WHITE);
#endif
    } else {
        display.setPartialWindow(0, 0, display.width(), display.height());
        display.fillScreen(GxEPD_WHITE);
    }

    setDisplayRotation(1);
    if (!drawMonoScreen(screen)) drawEinkMainScreen();
    refreshPanel(forceRedraw);

#ifdef TIMEDEBUG
    uint32_t elapsed = timer.read();
    if (elapsed > 10) {
        Serial.println("-->[EINK] Time used to showValues: " + String(elapsed));
    }
#endif
}

#endif  // SUPPORT_EINK
#endif  // CO2_Gadget_EINK_h
