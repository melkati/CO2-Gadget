

#ifndef CO2_Gadget_TFT_h
#define CO2_Gadget_TFT_h

#ifdef SUPPORT_TFT

// clang-format off
/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                          SETUP TFT DISPLAY FUNCTIONALITY                          *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
// clang-format on

#include <SPI.h>
#include <TFT_eSPI.h>
#include <esp_rom_crc.h>
#include <esp_task_wdt.h>

// https://tchapi.github.io/Adafruit-GFX-Font-Customiser/

// Load fonts for TTGO T-Display and others with 240x135 resolution
#if defined(TFT_WIDTH) && defined(TFT_HEIGHT)
#if TFT_WIDTH == 135 && TFT_HEIGHT == 240
#include "FontNotoSansBold15pt_mp.h"
#include "FontNotoSansBold20.h"
#include "FontNotoSansBold90ptDigits.h"
#define GFXFF 1
#define MINI_FONT FontNotoSansBold15pt_mp
#define SMALL_FONT FontNotoSansBold20
#define BIG_FONT FontNotoSansBold90ptDigits
#define FONTS_LOADED
#endif
#endif

// Load fonts for T-Display-S3 and others with 320x170 resolution
#if defined(TFT_WIDTH) && defined(TFT_HEIGHT)
#if TFT_WIDTH == 170 && TFT_HEIGHT == 320
#include "FontNotoSansBold120ptDigits.h"
#include "FontNotoSansBold15pt_mp.h"
#include "FontNotoSansBold20.h"
#define GFXFF 1
#define MINI_FONT FontNotoSansBold15pt_mp
#define SMALL_FONT FontNotoSansBold20
#define BIG_FONT FontNotoSansBold120ptDigits
#define FONTS_LOADED
#endif
#endif

// Load fonts for ST7789_240x320 and others with 320x240 resolution
#if defined(TFT_WIDTH) && defined(TFT_HEIGHT)
#if TFT_WIDTH == 240 && TFT_HEIGHT == 320
#include "FontNotoSansBold120ptDigits.h"
#include "FontNotoSansBold15pt_mp.h"
#include "FontNotoSansBold20.h"
#define GFXFF 1
#define MINI_FONT FontNotoSansBold15pt_mp
#define SMALL_FONT FontNotoSansBold20
#define BIG_FONT FontNotoSansBold120ptDigits
#define FONTS_LOADED
#endif
#endif

// Default fonts
#ifndef FONTS_LOADED
#include "FontNotoSansBold15pt_mp.h"
#include "FontNotoSansBold90ptDigits.h"
#include "FontNotoSansRegular20.h"
#define GFXFF 1
#define MINI_FONT FontNotoSansBold15pt_mp
#define SMALL_FONT FontNotoSansRegular20
#define BIG_FONT FontNotoSansBold90ptDigits
#endif

#include "bootlogo.h"
#include "icons.h"

uint16_t iconDefaultColor = TFT_CYAN;
uint16_t displayWidth;
uint16_t displayHeight;

TFT_eSPI tft = TFT_eSPI(TFT_WIDTH, TFT_HEIGHT);  // Invoke library, pins defined in platformio.ini
TFT_eSprite spr = TFT_eSprite(&tft);             // Sprite object "spr" with pointer to "tft" object

#include "CO2_Gadget_ScreenFile.h"

// Displays are used in landscape
#define SCREEN_W TFT_HEIGHT
#define SCREEN_H TFT_WIDTH

// Pixels of the big font below the baseline, not used by the digits
#if TFT_WIDTH == 135
#define BIG_FONT_BELOW_BASELINE 18
#define MAIN_VALUE_X (SCREEN_W - 32)
#else
#define BIG_FONT_BELOW_BASELINE 20
#define MAIN_VALUE_X (SCREEN_W - 33)
#endif

// The 320x240 display is taller: the main value goes near the middle
#if TFT_WIDTH == 240
#define MAIN_VALUE_Y (SCREEN_H - 108)
#define MAIN_UNITS_Y (SCREEN_H - 130)
#else
#define MAIN_VALUE_Y (SCREEN_H - 33)
#define MAIN_UNITS_Y (SCREEN_H - 50)
#endif

const ScreenItem mainScreenItems[] = {
    {ITEM_MAIN_VALUE, MAIN_VALUE_X, MAIN_VALUE_Y},
    {ITEM_MAIN_UNITS, SCREEN_W - 33, MAIN_UNITS_Y},
    {ITEM_SECONDARY_LEFT, 1, SCREEN_H - 25},
    {ITEM_SECONDARY_CENTER, 0, SCREEN_H - 25},
    {ITEM_SECONDARY_RIGHT, SCREEN_W, SCREEN_H - 25},
    {ITEM_BATTERY_ICON, SCREEN_W - 34, 2},
    {ITEM_BATTERY_VOLTAGE, SCREEN_W - 92, 2},
    {ITEM_STATUS_ICONS, 0, 0}};

const ScreenItem summaryScreenItems[] = {
    {ITEM_SUMMARY, 1, 27},
    {ITEM_BATTERY_ICON, SCREEN_W - 34, 2},
    {ITEM_BATTERY_VOLTAGE, SCREEN_W - 92, 2},
    {ITEM_STATUS_ICONS, 0, 0}};

const ScreenTemplate mainScreen = {mainScreenItems, sizeof(mainScreenItems) / sizeof(mainScreenItems[0]), TFT_BLACK};
const ScreenTemplate summaryScreen = {summaryScreenItems, sizeof(summaryScreenItems) / sizeof(summaryScreenItems[0]), TFT_BLACK};

#ifdef SUPPORT_SCREENSHOT
// Save display content as BMP file in SPIFFS (/screenshot.bmp)
File bmpFile;
uint32_t bytesSaved = 0;
volatile bool screenshotCaptureInProgress = false;
volatile bool screenshotCaptureReady = false;
volatile bool screenshotCaptureError = false;
volatile uint8_t screenshotCaptureProgress = 0;
TaskHandle_t screenshotTaskHandle = nullptr;
volatile uint32_t screenshotCaptureStartMs = 0;
// TTGO: readPixel() from a background task conflicts with the main loop's SPI
// write transactions (xQueueGenericSend assertion failure). Use this flag to
// defer the capture to the main-loop context (after displayShowValues finishes).
volatile bool screenshotPendingOnMainLoop = false;
char screenshotCaptureMessage[64] = "idle";
constexpr uint32_t SCREENSHOT_CAPTURE_TIMEOUT_MS = 45000;

void writeTwo(uint16_t word) {
    bmpFile.write(word & 0xFF);
    bmpFile.write((word >> 8) & 0xFF);
    bytesSaved += 2;
}

void writeFour(uint32_t word) {
    bmpFile.write(word & 0xFF);
    bmpFile.write((word >> 8) & 0xFF);
    bmpFile.write((word >> 16) & 0xFF);
    bmpFile.write((word >> 24) & 0xFF);
    bytesSaved += 4;
}

static inline uint16_t swapRedBlue565(uint16_t color) {
    return (color & 0x07E0) | ((color & 0xF800) >> 11) | ((color & 0x001F) << 11);
}

static inline void setScreenshotMessage(const char *msg) {
    if (msg == nullptr) return;
    strncpy(screenshotCaptureMessage, msg, sizeof(screenshotCaptureMessage) - 1);
    screenshotCaptureMessage[sizeof(screenshotCaptureMessage) - 1] = '\0';
}

static inline void updateScreenshotProgress(uint16_t rowsDone, uint16_t totalRows) {
    if (totalRows == 0) {
        screenshotCaptureProgress = 0;
        return;
    }
    uint8_t progress = (uint8_t)((uint32_t)rowsDone * 100UL / (uint32_t)totalRows);
    if (progress > 99) progress = 99;
    screenshotCaptureProgress = progress;
}

static inline void keepScreenshotTaskAlive() {
#if defined(ARDUINO_LILYGO_T_DISPLAY_S3) || defined(TDISPLAY_S3) || defined(LILYGO_T_DISPLAY_S3)
    esp_task_wdt_reset();
#endif
    delay(0);
}

void readDisplayTTGO(uint16_t height, uint16_t width, uint16_t *rowBuffer, uint16_t &rowsDone, uint16_t totalRows) {
#ifdef TTGO_TDISPLAY
    Serial.printf("-->[TFT ] Reading display for screenshot. Width: %d, Height: %d\n", width, height);
    delay(100);  // ST7789V needs settling time after write operations before RAMRD is reliable
    for (int32_t y = (int32_t)height - 1; y >= 0; y--) {
        for (uint16_t x = 0; x < width; x++) {
            rowBuffer[x] = tft.readPixel(x, y);
        }
        bmpFile.write((uint8_t *)rowBuffer, width * sizeof(uint16_t));
        bytesSaved += width * sizeof(uint16_t);
        rowsDone++;
        updateScreenshotProgress(rowsDone, totalRows);
        keepScreenshotTaskAlive();
    }
#endif
}

void readDisplayTDisplayS3(uint16_t height, uint16_t width, uint16_t *rowBuffer, uint16_t &rowsDone, uint16_t totalRows) {
#if defined(ARDUINO_LILYGO_T_DISPLAY_S3) || defined(TDISPLAY_S3) || defined(LILYGO_T_DISPLAY_S3)
    Serial.printf("-->[TFT ] Reading display for screenshot. Width: %d, Height: %d\n", width, height);
    delay(100);  // Allow parallel bus to settle before RAMRD
    for (int32_t y = (int32_t)height - 1; y >= 0; y--) {
        for (uint16_t x = 0; x < width; x++) {
              uint16_t pixel = tft.readPixel(x, y);
            // TFT_eSPI currently reports swapped red/blue channels on T-Display S3 readback.
            rowBuffer[x] = swapRedBlue565(pixel);
        }
        bmpFile.write((uint8_t *)rowBuffer, width * sizeof(uint16_t));
        bytesSaved += width * sizeof(uint16_t);
        rowsDone++;
        updateScreenshotProgress(rowsDone, totalRows);
        keepScreenshotTaskAlive();
    }
#endif
}

void readDisplayTDisplayST7789(uint16_t height, uint16_t width, uint16_t *rowBuffer, uint16_t &rowsDone, uint16_t totalRows) {
#ifdef ST7789_240x320
    Serial.printf("-->[TFT ] Reading display for screenshot. Width: %d, Height: %d\n", width, height);
    for (int32_t y = (int32_t)height - 1; y >= 0; y--) {
        for (uint16_t x = 0; x < width; x++) {
            rowBuffer[x] = tft.readPixel(x, y);
        }
        bmpFile.write((uint8_t *)rowBuffer, width * sizeof(uint16_t));
        bytesSaved += width * sizeof(uint16_t);
        rowsDone++;
        updateScreenshotProgress(rowsDone, totalRows);
        keepScreenshotTaskAlive();
    }
#endif
}

bool takeScreenshot() {
    uint16_t width = tft.width();
    uint16_t height = tft.height();
    uint32_t imageBytes = (uint32_t)width * (uint32_t)height * 2U;
    const uint32_t expectedSize = 14 + 40 + 12 + imageBytes;
    uint16_t rowsDone = 0;
    uint16_t totalRows = height;

    uint16_t *rowBuffer = (uint16_t *)malloc(width * sizeof(uint16_t));
    if (rowBuffer == nullptr) {
        setScreenshotMessage("no memory");
        Serial.println("-->[TFT ] Error: no memory for screenshot row buffer");
        return false;
    }

    bytesSaved = 0;
    SPIFFS.remove("/screenshot.bmp");
    // 4 KB of margin: SPIFFS also stores metadata, and writes get very slow when it is nearly full
    if (SPIFFS.totalBytes() - SPIFFS.usedBytes() < expectedSize + 4096) {
        free(rowBuffer);
        setScreenshotMessage("not enough space");
        Serial.println("-->[TFT ] Error: not enough free space for the screenshot");
        return false;
    }
    bmpFile = SPIFFS.open("/screenshot.bmp", FILE_WRITE);
    if (!bmpFile) {
        free(rowBuffer);
        setScreenshotMessage("open file failed");
        Serial.println("-->[TFT ] Error opening /screenshot.bmp for writing");
        return false;
    }

    // BMP file header (14 bytes)
    bmpFile.write('B');
    bmpFile.write('M');
    bytesSaved += 2;
    writeFour(expectedSize);  // file size
    writeFour(0);
    writeFour(14 + 40 + 12);  // pixel data offset

    // DIB header (BITMAPINFOHEADER, 40 bytes)
    writeFour(40);
    writeFour(width);
    writeFour(height);
    writeTwo(1);
    writeTwo(16);  // RGB565
    writeFour(3);  // BI_BITFIELDS
    writeFour(imageBytes);
    writeFour(0);
    writeFour(0);
    writeFour(0);
    writeFour(0);

    // Color masks for RGB565
    writeFour(0xF800);
    writeFour(0x07E0);
    writeFour(0x001F);

    readDisplayTTGO(height, width, rowBuffer, rowsDone, totalRows);
    readDisplayTDisplayS3(height, width, rowBuffer, rowsDone, totalRows);
    readDisplayTDisplayST7789(height, width, rowBuffer, rowsDone, totalRows);

    bmpFile.close();
    bmpFile = SPIFFS.open("/screenshot.bmp", FILE_READ);  // SPIFFS only updates the size when the file is closed
    uint32_t finalSize = bmpFile ? bmpFile.size() : 0;
    bmpFile.close();
    free(rowBuffer);

    screenshotCaptureProgress = 100;

    Serial.printf("-->[TFT ] Screenshot saved (%dx%d), bytes written: %lu, file size: %lu\n", width, height, (unsigned long)bytesSaved, (unsigned long)finalSize);
    if (finalSize != expectedSize) {  // The filesystem got full: do not offer a truncated image
        SPIFFS.remove("/screenshot.bmp");
        setScreenshotMessage("incomplete file");
        return false;
    }
    return true;
}

void screenshotCaptureTask(void *parameter) {
    bool ok = takeScreenshot();
    screenshotCaptureReady = ok;
    screenshotCaptureError = !ok;
    screenshotCaptureInProgress = false;
    screenshotCaptureStartMs = 0;
    if (ok) setScreenshotMessage("ready");
    screenshotTaskHandle = nullptr;
    vTaskDelete(nullptr);
}

bool startScreenshotCaptureAsync() {
    if (screenshotCaptureInProgress) return false;
    screenshotCaptureInProgress = true;
    screenshotCaptureReady = false;
    screenshotCaptureError = false;
    screenshotCaptureProgress = 0;
    screenshotCaptureStartMs = millis();
    setScreenshotMessage("capturing");
#ifdef TTGO_TDISPLAY
    // TTGO: readPixel() from a background task triggers an xQueueGenericSend
    // assertion because the main loop may hold the TFT SPI mutex mid-update.
    // Defer the actual capture to displayShowValues() (main-loop context) where
    // the SPI bus is known to be idle after the display update completes.
    screenshotPendingOnMainLoop = true;
    return true;
#else
    BaseType_t taskCreated = xTaskCreatePinnedToCore(
        screenshotCaptureTask,
        "ScreenshotTask",
        8192,
        nullptr,
        1,
        &screenshotTaskHandle,
        1);
    if (taskCreated != pdPASS) {
        screenshotCaptureInProgress = false;
        screenshotCaptureError = true;
        screenshotCaptureStartMs = 0;
        setScreenshotMessage("task create failed");
        return false;
    }
    return true;
#endif
}

void refreshScreenshotCaptureState() {
    if (!screenshotCaptureInProgress) return;
    if (screenshotCaptureStartMs == 0) return;
    if ((millis() - screenshotCaptureStartMs) < SCREENSHOT_CAPTURE_TIMEOUT_MS) return;

    if (screenshotTaskHandle != nullptr) {
        vTaskDelete(screenshotTaskHandle);
        screenshotTaskHandle = nullptr;
    }
    screenshotCaptureInProgress = false;
    screenshotCaptureReady = false;
    screenshotCaptureError = true;
    screenshotCaptureProgress = 0;
    screenshotCaptureStartMs = 0;
    setScreenshotMessage("timeout");
}

bool resetScreenshotCaptureState() {
    // Free the space of the last capture, unless one is still being written
    if (!screenshotCaptureInProgress) SPIFFS.remove("/screenshot.bmp");
    if (screenshotTaskHandle != nullptr) {
        vTaskDelete(screenshotTaskHandle);
        screenshotTaskHandle = nullptr;
    }
    screenshotCaptureInProgress = false;
    screenshotCaptureReady = false;
    screenshotCaptureError = false;
    screenshotCaptureProgress = 0;
    screenshotCaptureStartMs = 0;
    setScreenshotMessage("idle");
    return true;
}

bool isScreenshotCaptureInProgress() {
    refreshScreenshotCaptureState();
    return screenshotCaptureInProgress;
}

bool isScreenshotCaptureReady() {
    refreshScreenshotCaptureState();
    return screenshotCaptureReady;
}

bool hasScreenshotCaptureError() {
    refreshScreenshotCaptureState();
    return screenshotCaptureError;
}

uint8_t getScreenshotCaptureProgress() {
    return screenshotCaptureProgress;
}

const char *getScreenshotCaptureMessage() {
    return screenshotCaptureMessage;
}
#endif  // SUPPORT_SCREENSHOT

void setDisplayBrightness(uint16_t newBrightness) {
#ifdef TTGO_TDISPLAY
    if (actualDisplayBrightness != newBrightness) {
        // Serial.println("\n-->[TFT ] DisplayBrightness (user setting) value at: " + String(DisplayBrightness));
        // Serial.println("-->[TFT ] actualDisplayBrightness value at: " + String(actualDisplayBrightness));
        // Serial.println("-->[TFT ] New display brightness value at: " + String(newBrightness));
        // delay(20);
        analogWrite(TFT_BACKLIGHT, newBrightness);
        actualDisplayBrightness = newBrightness;
    }
#endif
#ifdef ARDUINO_LILYGO_T_DISPLAY_S3
    if (actualDisplayBrightness != newBrightness) {
        if (newBrightness == 0) {
            // Hold the backlight pin LOW for >3ms to force the backlight IC into complete shutdown.
            // Simple pulse-down would cycle the IC back to max brightness rather than turning it off.
            // Fixes #218 / #223: display fails to power off on T-Display S3.
            digitalWrite(TFT_BACKLIGHT, LOW);
            delay(5);  // 5ms >> 3ms threshold; IC shuts down completely
            // Pin remains LOW; IC stays off until next wake-up sequence
        } else {
            if (actualDisplayBrightness == 0) {
                // Waking from full shutdown: bring pin HIGH so the IC resets and powers up at
                // maximum brightness (level 16), then step down to the desired level.
                digitalWrite(TFT_BACKLIGHT, HIGH);
                delay(5);  // Allow IC to stabilize at level 16
                actualDisplayBrightness = 16;
            }
            uint16_t dif, i;
            if (newBrightness > actualDisplayBrightness)
                dif = 16 - (newBrightness - actualDisplayBrightness);
            else
                dif = actualDisplayBrightness - newBrightness;
            // Serial.printf("-->[TFT ] Change brightness %d levels\n", dif);
            for (i = 1; i <= dif; i++) {
                digitalWrite(TFT_BACKLIGHT, LOW);
                delayMicroseconds(20);
                digitalWrite(TFT_BACKLIGHT, HIGH);
            }
        }
        actualDisplayBrightness = newBrightness;
    }
#endif
#ifdef ST7789_240x320
    if (actualDisplayBrightness != newBrightness) {
        analogWrite(TFT_BACKLIGHT, newBrightness);
        actualDisplayBrightness = newBrightness;
    }
#endif
}

void displaySleep(bool value)  // https://github.com/Bodmer/TFT_eSPI/issues/715
{
    if (value) {
        tft.writecommand(0x10);  // Send command to put the display to sleep.
        delay(150);              // Delay for shutdown time before another command can be sent.
    } else {
        tft.init();  // This sends the wake up command and initialises the display
    }
}

void turnOffDisplay() {
    setDisplayBrightness(0);  // Turn off the display
}

void displaySplashScreen() {
    uint16_t eMarieteLogoWidth = 118;
    uint16_t eMarieteLogoHeight = 40;
    uint16_t CO2LogoWidth = 92;
    uint16_t CO2LogoHeight = 72;
    uint16_t GadgetLogoWidth = 122;
    uint16_t GadgetLogoHeight = 46;
#if TFT_WIDTH == 135 && TFT_HEIGHT == 240
    uint16_t eMarieteLogoX = 60;
    uint16_t eMarieteLogoY = 12;
    uint16_t CO2LogoX = 10;
    uint16_t CO2LogoY = 50;
    uint16_t GadgetLogoX = 112;
    uint16_t GadgetLogoY = 67;
#endif
#if TFT_WIDTH == 170 && TFT_HEIGHT == 320
    uint16_t eMarieteLogoX = 100;
    uint16_t eMarieteLogoY = 40;
    uint16_t CO2LogoX = 50;
    uint16_t CO2LogoY = 78;
    uint16_t GadgetLogoX = 152;
    uint16_t GadgetLogoY = 95;
#endif
#if TFT_WIDTH == 240 && TFT_HEIGHT == 320
    uint16_t eMarieteLogoX = 100;
    uint16_t eMarieteLogoY = 150;
    uint16_t CO2LogoX = 50;
    uint16_t CO2LogoY = 78;
    uint16_t GadgetLogoX = 152;
    uint16_t GadgetLogoY = 95;
#endif

    tft.fillScreen(TFT_WHITE);
    tft.setSwapBytes(true);
    tft.pushImage(eMarieteLogoX, eMarieteLogoY, eMarieteLogoWidth, eMarieteLogoHeight, eMarieteLogo);
    tft.pushImage(CO2LogoX, CO2LogoY, CO2LogoWidth, CO2LogoHeight, CO2Logo);
    tft.pushImage(GadgetLogoX, GadgetLogoY, GadgetLogoWidth, GadgetLogoHeight, GadgetLogo);
}

void initBacklight() {
#if defined(TTGO_TDISPLAY) || defined(ST7789_240x320)
    pinMode(TFT_BACKLIGHT, OUTPUT);
    // digitalWrite(TFT_BACKLIGHT, 1); Removed to revert as v.0.12.000 to try to fix #192
    setDisplayBrightness(DisplayBrightness);
#endif
#ifdef ARDUINO_LILYGO_T_DISPLAY_S3
    pinMode(TFT_BACKLIGHT, OUTPUT);
    // TFT_POWER_ON_BATTERY was already set HIGH in initDisplay() before tft.init();
    // assert it here too so initBacklight() is safe if called independently.
    pinMode(TFT_POWER_ON_BATTERY, OUTPUT);
    digitalWrite(TFT_POWER_ON_BATTERY, HIGH);
    delay(20);  // Pin starts LOW → >3 ms keeps IC in shutdown; then we wake it below
    digitalWrite(TFT_BACKLIGHT, HIGH);
    delay(5);   // Allow backlight IC (DW8904-compatible) to stabilize at level 16
    actualDisplayBrightness = 16;  // IC powers up at maximum level after wakeup from shutdown
    if (DisplayBrightness > 16)    // Prevent malfunction if upper values are stored in preferences
        DisplayBrightness = 16;
    if (DisplayBrightness == 0)    // Prevent permanent black screen: 0 shuts down the IC immediately
        DisplayBrightness = 1;
    setDisplayBrightness(DisplayBrightness);
#endif
}

void setDisplayReverse(bool reverse) {
    if (reverse) {
        Serial.printf("-->[TFT ] Set display reversed\n");
        tft.setRotation(3);
    } else {
        Serial.printf("-->[TFT ] Set display normal\n");
        tft.setRotation(1);
    }
    tft.fillScreen(TFT_BLACK);
    shouldRedrawDisplay = true;
}

#ifdef SUPPORT_SCREEN_FILES
void findInstalledScreens();
void restoreKeptScreens();
#endif

void initDisplay(bool fastMode = false) {
    if (!fastMode) Serial.printf("-->[TFT ] Initializing display\n");
    // Display is rotated 90 degrees vs phisical orientation
    displayWidth = TFT_HEIGHT;
    displayHeight = TFT_WIDTH;
#ifdef ARDUINO_LILYGO_T_DISPLAY_S3
    // Power on display BEFORE tft.init() so the panel is powered during initialization.
    // On battery-powered devices GPIO15 enables the boost converter; without it the
    // init commands reach an unpowered panel and the display stays blank.
    pinMode(TFT_POWER_ON_BATTERY, OUTPUT);
    digitalWrite(TFT_POWER_ON_BATTERY, HIGH);
#endif
    tft.init();
    setDisplayReverse(displayReverse);
    tft.setTextSize(2);
    if (!fastMode) {
        initBacklight();
        displaySplashScreen();  // Display init and splash screen
#ifdef SUPPORT_SCREEN_FILES
        findInstalledScreens();
#endif
        delay(2000);            // Enjoy the splash screen for 2 seconds
    } else {
        tft.fillScreen(TFT_BLACK);
        initBacklight();
#ifdef SUPPORT_SCREEN_FILES
        restoreKeptScreens();
#endif
    }
    spr.setColorDepth(16);
    spr.setTextWrap(false);
}

// Display a boxed  notification in the display
// parameters:
//      notificationText = string to display.
//      notificationTypes one of enum notificationTypes notifyNothing, notifyInfo, notifyWarning, notifyError
bool displayNotification(String notificationText, notificationTypes notificationType) {
    uint16_t textColor, boxColor, backgroundColor, boxMarging = 15;
    // if (notificationType=1) {
    textColor = TFT_RED;
    boxColor = TFT_SILVER;
    backgroundColor = TFT_BLUE;
    // }

    // TO-DO: Size rectangle to text size
    // int16_t textWidth = tft.textWidth(notificationText);
    // int16_t textHeight = tft.fontHeight();

    tft.setViewport(boxMarging, boxMarging, tft.width() - boxMarging * 2, tft.height() - boxMarging * 2);
    tft.fillRect(0, 0, tft.width(), tft.height(), backgroundColor);
    tft.drawRect(0, 0, tft.width(), tft.height(), boxColor);

    tft.setTextDatum(CC_DATUM);
    tft.setTextColor(textColor, backgroundColor);
    tft.loadFont(SMALL_FONT);
    tft.drawString(notificationText, tft.width() / 2, tft.height() / 2);
    tft.unloadFont();
    tft.resetViewport();
    shouldRedrawDisplay = true;  // Must redraw display to clear the notification
    return true;
}

// Display a boxed two line notification in the display
// parameters:
//      notificationText = string to display.
//      notificationTypes one of enum notificationTypes notifyNothing, notifyInfo, notifyWarning, notifyError
bool displayNotification(String notificationText, String notificationText2, notificationTypes notificationType) {
    uint16_t textColor, boxColor, backgroundColor, boxMarging = 10;
    // if (notificationType=1) {
    textColor = TFT_RED;
    boxColor = TFT_SILVER;
    backgroundColor = TFT_BLUE;
    // }

    // TO-DO: Size rectangle to text size
    int16_t textWidth = tft.textWidth(notificationText);
    int16_t textWidth2 = tft.textWidth(notificationText2);
    // int16_t textHeight = tft.fontHeight();

    tft.setViewport(boxMarging, boxMarging, tft.width() - boxMarging * 2, tft.height() - boxMarging * 2);
    tft.fillRect(0, 0, tft.width(), tft.height(), backgroundColor);
    tft.drawRect(0, 0, tft.width(), tft.height(), boxColor);

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(textColor, backgroundColor);
    tft.loadFont(SMALL_FONT);
    tft.drawString(notificationText, tft.width() / 2 - textWidth / 2, tft.height() / 5 * 1 + boxMarging);
    tft.drawString(notificationText2, tft.width() / 2 - textWidth2 / 2, tft.height() / 5 * 3 - boxMarging);
    tft.unloadFont();
    tft.resetViewport();
    shouldRedrawDisplay = true;  // Must redraw display to clear the notification
    return true;
}

uint16_t getBatteryColor(float batteryVoltage) {
    uint16_t color;
    if (batteryVoltage <= 3.6) {
        color = TFT_RED;
    } else if (batteryVoltage <= 3.8) {
        color = TFT_ORANGE;
    } else if (!workingOnExternalPower) {
        color = TFT_GREEN;
    } else {
        color = TFT_SKYBLUE;
    }
    return color;
}

// Background of what is being drawn: the one of the screen or, in a screen file, of the rectangle below
uint16_t canvasBackground = TFT_BLACK;

// Everything is drawn in the small sprite "spr" and then copied with this function to its place:
// the display, or a sprite with the whole screen when canvas is not null.
void pushToCanvas(TFT_eSprite *canvas, int32_t posX, int32_t posY) {
    if (canvas == nullptr) {
        spr.pushSprite(posX, posY);
    } else {
        spr.pushToSprite(canvas, posX, posY);
    }
    spr.deleteSprite();
}

void clearCanvas(TFT_eSprite *canvas, int32_t posX, int32_t posY, int32_t width, int32_t height) {
    if ((width <= 0) || (height <= 0)) return;
    if (canvas == nullptr) {
        tft.fillRect(posX, posY, width, height, canvasBackground);
    } else {
        canvas->fillRect(posX, posY, width, height, canvasBackground);
    }
}

// align: posX is the left end (0), the center (1) or the right end (2)
// Returns the position where the text ends, and in posX where it starts, with its left margin
int32_t drawCanvasText(TFT_eSprite *canvas, const uint8_t *font, const String &text, uint16_t color, int32_t &posX, int32_t posY, uint8_t align) {
    spr.loadFont(font);
    // The first letter is drawn without its left margin
    uint16_t glyph = 0;
    const int32_t margin = spr.getUnicodeIndex(text[0], &glyph) ? spr.gdX[glyph] : 0;
    const int32_t width = spr.textWidth(text);
    posX -= (margin + width) * align / 2;
    clearCanvas(canvas, posX, posY, margin, spr.fontHeight());
    if (spr.createSprite(width, spr.fontHeight()) != nullptr) {
        spr.fillSprite(canvasBackground);
        spr.setTextColor(color, canvasBackground);
        spr.setCursor(0, 0);
        spr.printToSprite(text);
        pushToCanvas(canvas, posX + margin, posY);
    }
    spr.unloadFont();
    return posX + margin + width;
}

int32_t drawCanvasText(TFT_eSprite *canvas, const uint8_t *font, const String &text, uint16_t color, int32_t posX, int32_t posY) {
    return drawCanvasText(canvas, font, text, color, posX, posY, 0);
}

void showBatteryVoltage(TFT_eSprite *canvas, int32_t posX, int32_t posY) {
    if ((!displayShowBatteryVoltage) || (!displayShowBattery) || (batteryVoltage < 1)) return;
    // Space padding helps over-write old numbers
    drawCanvasText(canvas, SMALL_FONT, " " + String(batteryVoltage, 1) + "V ", getBatteryColor(batteryVoltage), posX, posY);
}

void showBatteryIcon(TFT_eSprite *canvas, int32_t posX, int32_t posY) {
    uint16_t color;
    if ((!displayShowBattery) || (batteryVoltage < 1)) return;

    if (batteryLevel < 20) {
        color = TFT_RED;
    } else {
        color = TFT_SILVER;
    }

    if (batteryVoltage > 4.5) {  // Charging...
        color = iconDefaultColor;
    }

    if (spr.createSprite(34, 20) == nullptr) {
        Serial.printf("-->[TFT ] Error: sprite not created, not enough free RAM! Free RAM: %d\n", ESP.getFreeHeap());
        spr.deleteSprite();
        return;
    }

    // publishMQTTLogData("-->[TFT ] Battery Level: " + String(batteryLevel) + "%   Battery voltage: " + String(batteryVoltageNow) + "V  External power: " + String(workingOnExternalPower));

    spr.fillSprite(canvasBackground);

    if (workingOnExternalPower) {
        spr.drawRoundRect(12, 0, 16 + 4, 16 + 4, 2, ICON_BORDER_USB);
        spr.setSwapBytes(true);
        spr.drawBitmap(14, 2, iconUSB, 16, 16, canvasBackground, ICON_COLOR_USB);
    } else {
        uint32_t upperLine = 4;
        spr.drawRoundRect(0, upperLine, 32, 14, 2, color);  // Battery outter rectangle
        spr.drawLine(33, upperLine + 4, 33, upperLine + 10, color);
        if (batteryLevel > 20) spr.fillRect(4, upperLine + 2, 4, 10, color);
        if (batteryLevel > 40) spr.fillRect(11, upperLine + 2, 4, 10, color);
        if (batteryLevel > 60) spr.fillRect(18, upperLine + 2, 4, 10, color);
        if (batteryLevel > 80) spr.fillRect(25, upperLine + 2, 4, 10, color);
    }

    pushToCanvas(canvas, posX, posY);
}

// -----------------------------------------------------------------------------
// Status icon rendering.
//
// The icons are drawn through a template "Canvas" so the exact same drawing
// code can target either the physical TFT (tft) or an off-screen sprite (spr).
// The screen renders the whole strip into a sprite and pushes it in a
// single operation (see drawStatusIconStrip()), which avoids the black flash /
// flicker caused by clearing the strip directly on the panel before redrawing.
// -----------------------------------------------------------------------------
template <typename Canvas>
void showWiFiIconOn(Canvas &canvas, int32_t posX, int32_t posY) {
    if (!displayShowStatusIcons) return;
    bool wifiStatusActive = activeWIFI;
    bool isTimerDeepSleepWake = false;
#ifdef SUPPORT_LOW_POWER
    isTimerDeepSleepWake = (esp_reset_reason() == ESP_RST_DEEPSLEEP) && (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) && !interactiveMode;
    if (isTimerDeepSleepWake) {
        wifiStatusActive = deepSleepData.activeWifiOnWake;
    }
#endif
    if (!wifiStatusActive) return;

    // If captivePortalActive = true; draw a white circle instead of the WiFi icon. If forceCaptivePortalActive is also true, draw it blue
    if (captivePortalActive) {
        canvas.drawRect(posX - 2, posY - 2, 16 + 4, 16 + 4, canvasBackground);
        if (forceCaptivePortalActive) {
            canvas.fillCircle(posX + 8, posY + 8, 6, TFT_BLUE);
        } else {
            canvas.fillCircle(posX + 8, posY + 8, 6, TFT_WHITE);
        }
        return;
    }
    int16_t rssi = getWiFiRSSIForStatus();
    if (troubledWIFI) {
        canvas.drawRoundRect(posX - 2, posY - 2, 16 + 4, 16 + 4, 2, TFT_RED);
        canvas.drawBitmap(posX, posY, iconWiFi, 16, 16, canvasBackground, ICON_COLOR_WIFI_HIGH);
        return;
    }
    if (!isTimerDeepSleepWake && WiFi.status() != WL_CONNECTED) {
        canvas.drawRoundRect(posX - 2, posY - 2, 16 + 4, 16 + 4, 2, TFT_ORANGE);
        canvas.drawBitmap(posX, posY, iconWiFiLow, 16, 16, canvasBackground, ICON_COLOR_WIFI_LOW);
        return;
    }
    canvas.drawRoundRect(posX - 2, posY - 2, 16 + 4, 16 + 4, 2, ICON_BORDER_WIFI);
    if (deepSleepData.lastWifiRSSIValid) {
        int16_t signalStrength = abs(rssi);
        if (signalStrength < 60)
            canvas.drawBitmap(posX, posY, iconWiFi, 16, 16, canvasBackground, ICON_COLOR_WIFI_HIGH);
        else if (signalStrength < 70)
            canvas.drawBitmap(posX, posY, iconWiFiMed, 16, 16, canvasBackground, ICON_COLOR_WIFI_MED_HIGH);
        else if (signalStrength < 80)
            canvas.drawBitmap(posX, posY, iconWiFiMed, 16, 16, canvasBackground, ICON_COLOR_WIFI_MED);
        else
            canvas.drawBitmap(posX, posY, iconWiFiLow, 16, 16, canvasBackground, ICON_COLOR_WIFI_LOW);
    } else {
        canvas.drawBitmap(posX, posY, iconWiFiLow, 16, 16, canvasBackground, ICON_COLOR_WIFI_LOW);
    }
}

template <typename Canvas>
void showBLEIconOn(Canvas &canvas, int32_t posX, int32_t posY) {
    if (!displayShowStatusIcons) return;
    bool bleStatusActive = enableBLE && activeBLE;
#ifdef SUPPORT_LOW_POWER
    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) && !interactiveMode) {
        bleStatusActive = deepSleepData.activeBLEOnWake && enableBLE && activeBLE;
    }
#endif
    if (!bleStatusActive) return;

    canvas.drawRoundRect(posX - 2, posY - 2, 16 + 4, 16 + 4, 2, ICON_BORDER_BLE);
    canvas.drawBitmap(posX, posY, iconBLE, 16, 16, canvasBackground, ICON_COLOR_BLE);
}

template <typename Canvas>
void showBTHomeIconOn(Canvas &canvas, int32_t posX, int32_t posY) {
    if (!displayShowStatusIcons) return;
#ifdef SUPPORT_BTHOME_BLE
    bool bthomeStatusActive = enableBLE && activeBTHome;
#ifdef SUPPORT_LOW_POWER
    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) && !interactiveMode) {
        bthomeStatusActive = deepSleepData.activeBLEOnWake && enableBLE && activeBTHome;
    }
#endif
    if (!bthomeStatusActive) return;

    canvas.drawRoundRect(posX - 2, posY - 2, 16 + 4, 16 + 4, 2, ICON_BORDER_BTHOME);
    canvas.drawBitmap(posX, posY, iconBTHome, 16, 16, canvasBackground, ICON_COLOR_BTHOME);
#endif
}

template <typename Canvas>
void showMQTTIconOn(Canvas &canvas, int32_t posX, int32_t posY) {
    if (!displayShowStatusIcons) return;
    bool mqttStatusActive = activeMQTT;
#ifdef SUPPORT_LOW_POWER
    if ((esp_reset_reason() == ESP_RST_DEEPSLEEP) && (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) && !interactiveMode) {
        mqttStatusActive = deepSleepData.sendMQTTOnWake;
    }
#endif
    if (!mqttStatusActive) return;

    if (troubledMQTT) {
        canvas.drawRoundRect(posX - 2, posY - 2, 16 + 4, 16 + 4, 2, TFT_RED);
        canvas.drawBitmap(posX, posY, iconMQTT, 16, 16, canvasBackground, ICON_COLOR_MQTT);
        return;
    }
    canvas.drawRoundRect(posX - 2, posY - 2, 16 + 4, 16 + 4, 2, ICON_BORDER_MQTT);
    canvas.drawBitmap(posX, posY, iconMQTT, 16, 16, canvasBackground, ICON_COLOR_MQTT);
}

template <typename Canvas>
void showEspNowIconOn(Canvas &canvas, int32_t posX, int32_t posY) {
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
        canvas.drawRoundRect(posX - 2, posY - 2, 16 + 4, 16 + 4, 2, TFT_RED);
        canvas.drawBitmap(posX, posY, iconEspNow, 16, 16, canvasBackground, ICON_COLOR_ESPNOW);
        return;
    }
    canvas.drawRoundRect(posX - 2, posY - 2, 16 + 4, 16 + 4, 2, ICON_BORDER_ESPNOW);
    canvas.drawBitmap(posX, posY, iconEspNow, 16, 16, canvasBackground, ICON_COLOR_ESPNOW);
#endif
}

// Render the whole left status-icon strip into a sprite and push it in one go.
// Atomic update => no black flash and no icons "popping in" one by one.
void drawStatusIconStrip(TFT_eSprite *canvas, int32_t posX, int32_t posY) {
    const int32_t iconStep = 24;
#ifdef SUPPORT_BTHOME_BLE
    const uint8_t iconCount = 5;
#else
    const uint8_t iconCount = 4;
#endif
    if (spr.createSprite(iconCount * iconStep, 22) == nullptr) {
        // Not enough RAM for the strip buffer: skip this refresh instead of
        // falling back to the flickering clear-and-redraw path.
        return;
    }
    spr.fillSprite(canvasBackground);
    int32_t iconX = 2;
    showBLEIconOn(spr, iconX, 2);
#ifdef SUPPORT_BTHOME_BLE
    showBTHomeIconOn(spr, iconX += iconStep, 2);
#endif
    showWiFiIconOn(spr, iconX += iconStep, 2);
    showMQTTIconOn(spr, iconX += iconStep, 2);
    showEspNowIconOn(spr, iconX += iconStep, (SCREEN_H == 135) ? 1 : 2);
    pushToCanvas(canvas, posX, posY);
}

uint16_t getTemperatureColor(float temp) {
    uint16_t color;
    if (temp >= 30) {
        color = TFT_ORANGE;
    } else if (temp >= 10) {
        color = TFT_LIGHTGREY;
    } else {
        color = TFT_SKYBLUE;
    }
    return color;
}

uint16_t getHumidityColor(float hum) {
    uint16_t color;
    if (hum <= 25) {
        color = TFT_RED;
    } else if (hum < 40) {
        color = TFT_ORANGE;
    } else if (hum <= 60) {
        color = TFT_LIGHTGREY;
    } else if (hum < 75) {
        color = TFT_SKYBLUE;
    } else {
        color = TFT_BLUE;
    }
    return color;
}

uint16_t getCO2Color(uint16_t co2) {
    uint16_t color;
    if (co2 < co2OrangeRange) {
        color = TFT_GREEN;
    } else if (co2 < co2RedRange) {
        color = TFT_ORANGE;
    } else {
        color = TFT_RED;
    }
    return color;
}

// Limits in µg/m³: WHO guideline (2021) and interim target 3, both for the average of 24 hours
uint16_t getPM25Color(uint16_t value) {
    return (value <= 15) ? TFT_GREEN : (value <= 37) ? TFT_ORANGE : TFT_RED;
}

uint16_t getMeasurementColor(uint8_t measurement) {
    if (!hasReading(measurement)) return TFT_WHITE;
    switch (measurement) {
        case MEASUREMENT_CO2:
            return getCO2Color(co2);
        case MEASUREMENT_TEMPERATURE:
            return getTemperatureColor(temp);
        case MEASUREMENT_HUMIDITY:
            return getHumidityColor(hum);
        case MEASUREMENT_PM25:
            return getPM25Color(pm25);
        default:
            return TFT_WHITE;  // There are no limits for the other particle sizes
    }
}

const int32_t MEASUREMENT_ICON_WIDTH = 18;  // With the space before the text
const int32_t SMALL_FONT_HEIGHT = 21;

// Only the temperature and the humidity have an icon
void drawMeasurementIcon(TFT_eSprite *canvas, uint8_t measurement, int32_t posX, int32_t posY) {
    const uint16_t *icon = (measurement == MEASUREMENT_TEMPERATURE) ? iconTemperature : iconHumidity;
    if (spr.createSprite(MEASUREMENT_ICON_WIDTH, SMALL_FONT_HEIGHT) == nullptr) return;  // As high as its text
    spr.fillSprite(canvasBackground);
    for (int32_t i = 0; i < 256; i++) {
        if (icon[i]) spr.drawPixel(i % 16, i / 16, icon[i]);
    }
    pushToCanvas(canvas, posX, posY);
}

// Width kept for a secondary value, with its icon and the longest text
int32_t getSecondaryWidth(uint8_t measurement) {
    switch (measurement) {
        case MEASUREMENT_CO2:
            return 92;
        case MEASUREMENT_TEMPERATURE:
            return 84;
        case MEASUREMENT_HUMIDITY:
            return (hum < 99.5f) ? 60 : 70;  // "100%" needs more
        case MEASUREMENT_PM25:
            return 72;
        default:
            return 0;
    }
}

void showSecondaryValue(TFT_eSprite *canvas, uint8_t measurement, int32_t posX, int32_t posY) {
    String text;
    bool hasIcon = false;
    const int32_t rightEnd = posX + getSecondaryWidth(measurement);
    switch (measurement) {
        case MEASUREMENT_CO2:
            text = getMeasurementText(measurement);
            if (text.length() == 0) return;
            text += "ppm";
            break;
        case MEASUREMENT_TEMPERATURE:
            text = showFahrenheit ? String(tempFahrenheit, 1) + "°F" : String(temp, 1) + "°C";
            hasIcon = true;
            break;
        case MEASUREMENT_HUMIDITY:
            text = String(hum, 0) + "%";
            hasIcon = true;
            break;
        case MEASUREMENT_PM25:
            text = getMeasurementText(measurement);
            text = "PM " + (text.length() ? text : String("--"));
            break;
        default:
            return;
    }
    if (hasIcon) {
        drawMeasurementIcon(canvas, measurement, posX, posY);
        posX += MEASUREMENT_ICON_WIDTH;
    }
    posX = drawCanvasText(canvas, SMALL_FONT, text, getMeasurementColor(measurement), posX, posY);
    clearCanvas(canvas, posX, posY, rightEnd - posX, 20);  // Remains of a longer text
}

int32_t getBigWidth(char character) {
    if (character == '.') return spr.textWidth(".");
    const int32_t digitWidth = spr.textWidth("0");
    return (character == '-') ? digitWidth / 2 : digitWidth;
}

// Draws with the big font, already loaded in the sprite, which only has digits and the point. Each
// character has its own sprite to use little RAM. posX is the right end, and returns the left one.
bool drawBigText(TFT_eSprite *canvas, const String &text, uint16_t color, int32_t &posX, int32_t top, int32_t height) {
    for (int i = text.length() - 1; i >= 0; i--) {
        char character[2] = {text[i], 0};
        const int32_t width = getBigWidth(text[i]);
        posX -= width;
        if (spr.createSprite(width, height) == nullptr) return false;
        spr.fillSprite(canvasBackground);
        if (text[i] == '-') {
            spr.fillRect(width / 8, height * 2 / 3, width * 3 / 4, height / 12, color);
        } else {
            spr.setTextColor(color, canvasBackground);
            spr.setTextDatum(TR_DATUM);
            if (text[i] == '.') {
                spr.drawString(character, width, 0);
            } else {
                spr.drawNumber(text[i] - '0', width, 0);  // Aligns all the digits as if they had the same width
            }
        }
        pushToCanvas(canvas, posX, top);
    }
    return true;
}

void showMainValue(TFT_eSprite *canvas, uint8_t measurement, int32_t posX, int32_t posY, bool forceRedraw) {
    static String shownText;
    static uint16_t shownColor;
    String text = getMeasurementText(measurement);
    uint16_t color = getMeasurementColor(measurement);
    if ((text.length() == 0) && (measurement == MEASUREMENT_PM25)) text = "--";  // The particle sensor stopped
    if (text.length() == 0) return;
    if (!forceRedraw && (text == shownText) && (color == shownColor)) return;

    spr.loadFont(BIG_FONT);
    int32_t height = spr.fontHeight() - BIG_FONT_BELOW_BASELINE;
    int32_t top = max((int32_t)0, posY - height);
    int32_t left = max((int32_t)0, posX - getBigWidth('0') * 4);  // Four digits
    const bool complete = drawBigText(canvas, text, color, posX, top, height);
    spr.unloadFont();
    if (complete) clearCanvas(canvas, left, top, posX - left, height);  // Remains of a longer value
    if (canvas == nullptr) {
        shownText = complete ? text : String();  // Draw it again next time if something is missing
        shownColor = color;
    }
}

void showMainUnits(TFT_eSprite *canvas, uint8_t measurement, int32_t posX, int32_t posY) {
    uint16_t color = getMeasurementColor(measurement);
    if (measurement == MEASUREMENT_CO2) {
        drawCanvasText(canvas, MINI_FONT, "ppm", color, posX, posY);
        return;
    }
    posY -= 4;  // Same baseline as "ppm"
    const char *text = "2.5";
    if (measurement == MEASUREMENT_PM25) {  // µg/m³ does not fit: "PM" and, below, "2.5"
        drawCanvasText(canvas, SMALL_FONT, "PM", color, posX, posY - 21);
        posX++;  // "P" has one pixel of margin and "2" has none
    }
    if (measurement == MEASUREMENT_TEMPERATURE) text = showFahrenheit ? "°F" : "°C";
    if (measurement == MEASUREMENT_HUMIDITY) text = "%";
    drawCanvasText(canvas, SMALL_FONT, text, color, posX, posY);
}

void showSummary(TFT_eSprite *canvas, int32_t posX, int32_t posY, bool forceRedraw) {
    static uint32_t lastDrawn = 0;
    if (!forceRedraw && (millis() - lastDrawn < 1000)) return;  // Many texts: do not slow down every loop
    if (canvas == nullptr) lastDrawn = millis();

    const int32_t rowHeight = (SCREEN_H - posY) / 4;
    int32_t rowY = posY;
    for (uint8_t measurement : {MEASUREMENT_CO2, MEASUREMENT_TEMPERATURE, MEASUREMENT_HUMIDITY}) {
        if (!isMeasurementAvailable(measurement)) continue;
        showSecondaryValue(canvas, measurement, posX, rowY);
        rowY += rowHeight;
    }

    if (!isScreenAvailable(SCREEN_PARTICLES)) return;
    const struct {
        const char *name;
        uint8_t measurement;
    } particles[] = {{"PM1 ", MEASUREMENT_PM1}, {"PM2.5 ", MEASUREMENT_PM25}, {"PM4 ", MEASUREMENT_PM4}, {"PM10 ", MEASUREMENT_PM10}};
    rowY = posY;
    for (const auto &size : particles) {
        if (!isMeasurementAvailable(size.measurement)) continue;
        const String text = getMeasurementText(size.measurement);
        const int32_t endX = drawCanvasText(canvas, SMALL_FONT, size.name + (text.length() ? text : String("--")), getMeasurementColor(size.measurement), SCREEN_W / 2 + 8, rowY);
        clearCanvas(canvas, endX, rowY, SCREEN_W - endX, 20);  // Remains of a longer text
        rowY += rowHeight;
    }
}

// TFT_eSPI::loadFont() does not check its malloc() results, so drawing while the heap is nearly
// exhausted (e.g. during a burst of web requests) panics with StoreProhibited. Skip the update and
// let a later loop draw it.
#ifndef TFT_MIN_FREE_HEAP
#define TFT_MIN_FREE_HEAP 16000
#endif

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
        if (ESP.getFreeHeap() > TFT_MIN_FREE_HEAP + sizeof(ScreenFile) + size * 3) screen = (ScreenFile *)calloc(1, sizeof(ScreenFile));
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
        if (error != nullptr) Serial.printf("-->[TFT ] Screen file %s not used. Wrong: %s%s\n", path.c_str(), error, (wrongItem >= 0) ? (" in item " + String(wrongItem + 1)).c_str() : "");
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
                Serial.printf("-->[TFT ] Screen file %s not kept for low power mode: no room\n", path.c_str());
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
    ScreenFile *file = (ESP.getFreeHeap() > TFT_MIN_FREE_HEAP + sizeof(ScreenFile)) ? (ScreenFile *)calloc(1, sizeof(ScreenFile)) : nullptr;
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
    addValue(2, 2, 0, isOnlyParticles() ? TEXT_PM25 : TEXT_CO2, STAT_NONE);
    addValue(SCREEN_W - 2, 2, 2, 0, STAT_PERIOD);
    addValue(2, SCREEN_H - 21, 0, TEXT_MIN, STAT_MIN);
    if (SCREEN_W >= 320) addValue(SCREEN_W / 2, SCREEN_H - 21, 1, TEXT_AVERAGE, STAT_AVERAGE);
    addValue(SCREEN_W - 2, SCREEN_H - 21, 2, TEXT_MAX, STAT_MAX);
    ScreenItem &chart = file->items[count++];
    chart.type = ITEM_CHART;
    chart.y = 26;
    chart.x2 = SCREEN_W - 1;
    chart.y2 = SCREEN_H - 26;
    chart.source = source;
    chart.autoColor = chart.fill = true;
    chart.hours = HISTORY_MAX_HOURS;
    file->setTemplate(count, TFT_BLACK);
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
        Serial.printf("-->[TFT ] Screen file %s: %d items\n", path.c_str(), screenFile->screen.itemCount);
        return;
    }
    if (error == screenFileNoMemory) screenFileRetryMillis = millis() | 1;
    Serial.printf("-->[TFT ] Screen file %s not used. Wrong: %s", path.c_str(), error);
    Serial.println((wrongItem >= 0) ? " in item " + String(wrongItem + 1) : String());
}

uint16_t getHistoryColor(uint8_t measurement, uint16_t value) {
    if (value == HISTORY_GAP) return TFT_WHITE;
    return (measurement == MEASUREMENT_PM25) ? getPM25Color(value) : getCO2Color(value);
}

uint16_t getItemColor(const ScreenItem &item) {
    if (item.autoColor && (item.type == ITEM_VALUE) && (item.stat != STAT_NONE)) {
        return (item.stat == STAT_PERIOD) ? TFT_WHITE : getHistoryColor(item.source, getHistoryStat(item.source, item.stat, item.hours));
    }
    return item.autoColor ? getMeasurementColor(item.source) : item.color;
}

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

String getItemText(const ScreenItem &item) {
    if (item.type == ITEM_UNITS) return getUnitsText(item.source);
    String text = screenFile->texts + item.x2;
    if (item.type == ITEM_VALUE) {
        const uint16_t stat = (item.stat == STAT_NONE) ? HISTORY_GAP : getHistoryStat(item.source, item.stat, item.hours);
        const String value = (item.stat == STAT_NONE) ? getMeasurementText(item.source) : (stat == HISTORY_GAP) ? String() : String(stat);
        text += value.length() ? value.c_str() : "--";
        if (item.units) text += (item.stat == STAT_PERIOD) ? " h" : getUnitsText(item.source);
    }
    return text;
}

// A text goes on the last filled rectangle that contains its x, y
uint16_t getItemBackground(uint8_t index) {
    const ScreenItem &item = screenFile->items[index];
    while (index-- > 0) {
        const ScreenItem &below = screenFile->items[index];
        if ((below.type == ITEM_RECT) && below.fill && !isItemHidden(below) && (item.x >= below.x) && (item.x <= below.x2 + 1) && (item.y >= below.y) && (item.y <= below.y2)) return getItemColor(below);
    }
    return screenFile->screen.background;
}

// Everything must be drawn again if a line or rectangle has the color of a measurement and it changes, and
// if an item appears or disappears
bool mustRedrawFile() {
    for (uint8_t i = 0; i < screenFile->screen.itemCount; i++) {
        const ScreenItem &item = screenFile->items[i];
        const ScreenItemState &state = screenFile->state[i];
        if (state.hidden != isItemHidden(item)) return true;
        if (state.hidden) continue;  // Not drawn, so its color is not stored
        if (((item.type == ITEM_LINE) || (item.type == ITEM_RECT)) && item.autoColor && (state.color != getItemColor(item))) return true;
    }
    return false;
}

void drawShape(TFT_eSPI &target, const ScreenItem &item, uint16_t color) {
    const int32_t width = item.x2 - item.x + 1, height = item.y2 - item.y + 1;
    if (item.type == ITEM_LINE) {
        target.drawLine(item.x, item.y, item.x2, item.y2, color);
    } else if (item.fill) {
        target.fillRoundRect(item.x, item.y, width, height, item.radius, color);
    } else {
        target.drawRoundRect(item.x, item.y, width, height, item.radius, color);
    }
}

// Area drawn since the start of an update. The items after it that touch it must be drawn again
struct DrawnArea {
    int16_t left, top, right, bottom;
} drawnArea;

void addDrawnArea(int32_t left, int32_t top, int32_t right, int32_t bottom) {
    drawnArea.left = min((int32_t)drawnArea.left, left);
    drawnArea.top = min((int32_t)drawnArea.top, top);
    drawnArea.right = max((int32_t)drawnArea.right, right);
    drawnArea.bottom = max((int32_t)drawnArea.bottom, bottom);
}

// Column by column, each one with its background, so it does not flicker when it moves
void drawChart(TFT_eSPI &target, const ScreenItem &item) {
    uint16_t orange, red;
    getHistoryLimits(item.source, orange, red);
    const HistoryChart chart(item.source, item.hours, item.x2 - item.x + 1, item.y2 - item.y + 1);
    uint16_t previous = 0;
    for (uint16_t column = 0; column < chart.columns; column++) {
        const int32_t x = item.x + column;
        const uint16_t value = chart.getValue(column);
        uint16_t first, end;
        previous = chart.getRows(value, previous, item.fill, first, end);
        if (end < chart.rows) target.drawFastVLine(x, item.y, chart.rows - end, canvasBackground);
        if (end > first) target.drawFastVLine(x, item.y + chart.rows - end, end - first, item.autoColor ? getHistoryColor(item.source, value) : item.color);
        if (first > 0) target.drawFastVLine(x, item.y + chart.rows - first, first, canvasBackground);
        if (column % 4 != 0) continue;
        for (uint16_t limit : {orange, red}) {
            if ((limit <= chart.bottom) || (limit >= chart.top)) continue;
            const uint16_t row = chart.getHeight(limit) - 1;
            if ((row < first) || (row >= end)) target.drawPixel(x, item.y + chart.rows - 1 - row, TFT_DARKGREY);
        }
    }
}

// Changes with a new value in the history or other thresholds
uint32_t getChartId(const ScreenItem &item) {
    uint16_t orange, red;
    getHistoryLimits(item.source, orange, red);
    return getHistoryId() + orange * 65536UL + red;
}

// The time also passes in a chart when the readings do not change enough to draw them again
bool isChartOutdated() {
    if (screenFile == nullptr) return false;
    for (uint8_t i = 0; i < screenFile->screen.itemCount; i++) {
        const ScreenItem &item = screenFile->items[i];
        if ((item.type == ITEM_CHART) && !isItemHidden(item) && (screenFile->state[i].text != getChartId(item))) return true;
    }
    return false;
}

void drawFileItem(TFT_eSprite *canvas, uint8_t index, bool forceRedraw) {
    const ScreenItem &item = screenFile->items[index];
    ScreenItemState &state = screenFile->state[index];
    if (item.type == ITEM_CHART) {
        const uint32_t shown = getChartId(item);
        if (!forceRedraw && (shown == state.text)) return;
        drawChart(canvas ? *canvas : tft, item);
        if (canvas != nullptr) return;
        if (!forceRedraw) addDrawnArea(item.x, item.y, item.x2 + 1, item.y2 + 1);
        state.text = shown;
        return;
    }
    const uint16_t color = getItemColor(item);
    if (item.type >= ITEM_LINE) {
        if (forceRedraw) drawShape(canvas ? *canvas : tft, item, color);
        if (canvas == nullptr) state.color = color;
        return;
    }

    const String text = getItemText(item);
    const uint32_t checksum = esp_rom_crc32_le(0, (const uint8_t *)text.c_str(), text.length());
    const bool isCovered = (item.y < drawnArea.bottom) && (item.y + SMALL_FONT_HEIGHT > drawnArea.top) && (state.left < drawnArea.right) && (state.right > drawnArea.left);
    if (!forceRedraw && !isCovered && (color == state.color) && (checksum == state.text)) return;
    int32_t left = item.x, right, height = SMALL_FONT_HEIGHT;
    bool complete = true;
    if (item.font == FONT_ROLE_BIG) {
        spr.loadFont(BIG_FONT);
        height = spr.fontHeight() - BIG_FONT_BELOW_BASELINE;
        int32_t width = 0;
        for (char character : text) width += getBigWidth(character);
        right = left = item.x + width - width * item.align / 2;
        complete = drawBigText(canvas, text, color, left, item.y, height);
        spr.unloadFont();
    } else {
        if (item.icon) left += MEASUREMENT_ICON_WIDTH * (2 - item.align) / 2;
        right = drawCanvasText(canvas, (item.font == FONT_ROLE_MINI) ? MINI_FONT : SMALL_FONT, text, color, left, item.y, item.align);
        if (item.icon) {
            left -= MEASUREMENT_ICON_WIDTH;
            drawMeasurementIcon(canvas, item.source, left, item.y);
        }
    }
    if (canvas != nullptr) return;
    if (!forceRedraw) {  // Remains of a longer text
        clearCanvas(canvas, state.left, item.y, left - state.left, height);
        clearCanvas(canvas, right, item.y, state.right - right, height);
        addDrawnArea(min(left, (int32_t)state.left), item.y, max(right, (int32_t)state.right), item.y + height);
    }
    state.left = left;
    state.right = right;
    state.color = color;
    state.text = complete ? checksum : ~checksum;  // Draw it again next time if something is missing
}
#endif  // SUPPORT_SCREEN_FILES

// Draws a screen on the display, or on a sprite of the same size when canvas is not null
void drawScreen(uint8_t screenId, TFT_eSprite *canvas, bool forceRedraw) {
#ifdef SUPPORT_SCREEN_FILES
    static bool fileChanged = false;  // Kept until the display is drawn, not a sprite
    const bool hadFile = (screenFile != nullptr);
    if (screenFilesChanged) fileChanged = true;
    loadScreenFile(screenId);
    if (hadFile != (screenFile != nullptr)) fileChanged = true;
    if (canvas == nullptr) {
        if (fileChanged) forceRedraw = true;
        fileChanged = false;
    }
    if ((screenFile != nullptr) && (canvas == nullptr) && mustRedrawFile()) forceRedraw = true;
    drawnArea = {SCREEN_W, SCREEN_H, 0, 0};
    const ScreenTemplate &screen = (screenFile != nullptr) ? screenFile->screen : (screenId == SCREEN_SUMMARY) ? summaryScreen : mainScreen;
#else
    const ScreenTemplate &screen = (screenId == SCREEN_SUMMARY) ? summaryScreen : mainScreen;
#endif
    canvasBackground = screen.background;
    ShownMeasurements shown = getScreenMeasurements(screenId);
    int32_t leftEnd = 0, rightStart = SCREEN_W;
    if (canvas != nullptr) {
        forceRedraw = true;
    } else {
        // Clear the display when the screen or its measurements change, or the old values would remain
        static ShownMeasurements lastShown;
        static uint8_t lastScreen = SCREEN_NONE;
        static int32_t lastHumidityWidth = 0;  // It moves the values
        const int32_t humidityWidth = getSecondaryWidth(MEASUREMENT_HUMIDITY);
        if ((lastScreen != screenId) || (lastHumidityWidth != humidityWidth) || (memcmp(&lastShown, &shown, sizeof(shown)) != 0)) forceRedraw = true;
        lastHumidityWidth = humidityWidth;
        lastShown = shown;
        lastScreen = screenId;
    }
    if (forceRedraw) clearCanvas(canvas, 0, 0, SCREEN_W, SCREEN_H);  // Remove previous remains in the screen

    for (uint8_t i = 0; i < screen.itemCount; i++) {
        const ScreenItem &item = screen.items[i];
        if (item.type == ITEM_SECONDARY_LEFT) leftEnd = item.x + getSecondaryWidth(shown.secondary[0]);
        if (item.type == ITEM_SECONDARY_RIGHT) rightStart = item.x - getSecondaryWidth(shown.secondary[2]);
    }

    for (uint8_t i = 0; i < screen.itemCount; i++) {
        const ScreenItem &item = screen.items[i];
#ifdef SUPPORT_SCREEN_FILES
        if (screenFile != nullptr) {
            const bool hidden = isItemHidden(item);
            if (canvas == nullptr) screenFile->state[i].hidden = hidden;
            if (hidden) continue;
            canvasBackground = getItemBackground(i);
        }
#endif
        switch (item.type) {
            case ITEM_MAIN_VALUE:
                showMainValue(canvas, shown.main, item.x, item.y, forceRedraw);
                break;
            case ITEM_MAIN_UNITS:
                showMainUnits(canvas, shown.main, item.x, item.y);
                break;
            case ITEM_SECONDARY_LEFT:
                showSecondaryValue(canvas, shown.secondary[0], item.x, item.y);
                break;
            case ITEM_SECONDARY_CENTER: {
                int32_t space = rightStart - leftEnd - getSecondaryWidth(shown.secondary[1]);
                // Only if it fits. The widths have some pixels to spare: enough for 100% of humidity in 240 pixels
                if (space >= -7) showSecondaryValue(canvas, shown.secondary[1], leftEnd + (space >> 1), item.y);
                break;
            }
            case ITEM_SECONDARY_RIGHT:
                showSecondaryValue(canvas, shown.secondary[2], rightStart, item.y);
                break;
            case ITEM_BATTERY_ICON:
                showBatteryIcon(canvas, item.x, item.y);
                break;
            case ITEM_BATTERY_VOLTAGE:
                showBatteryVoltage(canvas, item.x, item.y);
                break;
            case ITEM_STATUS_ICONS:
                drawStatusIconStrip(canvas, item.x, item.y);
                break;
            case ITEM_SUMMARY:
                showSummary(canvas, item.x, item.y, forceRedraw);
                break;
#ifdef SUPPORT_SCREEN_FILES
            default:
                drawFileItem(canvas, i, forceRedraw);
                break;
#endif
        }
    }
}

// Takes over the screen during a calibration, and without readings. Sets forceRedraw when the readings must come back.
bool showCalibrationNotice(bool &forceRedraw) {
    static String shown;
    String line1, line2, line3;
    if (!getCalibrationNotice(line1, line2, line3, true)) {
        if (shown.length()) forceRedraw = true;
        shown = "";
        return false;
    }
    if (!forceRedraw && (shown == line1 + line2 + line3)) return true;
    // Only the first time: clearing it every second, with the time, makes it flicker
    if (forceRedraw || !shown.length()) tft.fillScreen(TFT_BLACK);
    shown = line1 + line2 + line3;
    uint8_t datum = tft.getTextDatum();
    tft.loadFont(SMALL_FONT);
    tft.setTextDatum(CC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextPadding(tft.width());  // Each line clears the previous one
    tft.drawString(line1, tft.width() / 2, tft.height() / 4);
    tft.drawString(line2, tft.width() / 2, tft.height() / 2);
    tft.drawString(line3, tft.width() / 2, tft.height() * 3 / 4);
    tft.setTextPadding(0);
    tft.unloadFont();
    tft.setTextDatum(datum);
    return true;
}

void displayShowValues(bool forceRedraw = false) {
    if (ESP.getFreeHeap() < TFT_MIN_FREE_HEAP) {
        if (forceRedraw) redrawDisplayOnNextLoop = true;
        return;
    }
    if (endRequestedScreen()) forceRedraw = true;
    if (showCalibrationNotice(forceRedraw)) {
        carouselMillis = millis();
        return;
    }
    if (updateCarousel()) forceRedraw = true;
    if (forceRedraw) {
        thresholdsManager.updatePreviousValues(DISPLAY_SHOW, co2, temp, hum);
    } else {
#ifdef SUPPORT_SCREEN_FILES
        if (!passesThresholds(DISPLAY_SHOW) && !isChartOutdated()) return;
#else
        if (!passesThresholds(DISPLAY_SHOW)) return;
#endif
    }
    uint8_t currentDatum = tft.getTextDatum();
    if (redrawDisplayOnNextLoop) {
        shouldRedrawDisplay = true;
        redrawDisplayOnNextLoop = false;
    }
    if (shouldRedrawDisplay) {
        forceRedraw = true;
        Serial.println("-->[TFT ] Forcing display redraw");        
    }
    tft.unloadFont();
    if (forceRedraw) {
        Serial.println("-->[TFT ] Displaying values. Force Redraw: " + String(forceRedraw ? "true" : "false"));
    }
    drawScreen(getCurrentScreen(), nullptr, forceRedraw);
    forceRedraw = false;
    shouldRedrawDisplay = false;

    // Revert the datum setting
    tft.loadFont(SMALL_FONT);

    tft.setTextDatum(currentDatum);
    tft.setTextSize(2);

#if defined(TTGO_TDISPLAY) && defined(SUPPORT_SCREENSHOT)
    // Run deferred screenshot here — SPI bus is idle after the display update.
    if (screenshotPendingOnMainLoop) {
        screenshotPendingOnMainLoop = false;
        bool ok = takeScreenshot();
        screenshotCaptureReady = ok;
        screenshotCaptureError = !ok;
        screenshotCaptureInProgress = false;
        screenshotCaptureStartMs = 0;
        if (ok) setScreenshotMessage("ready");
    }
#endif
}

#endif  // SUPPORT_TFT
#endif  // CO2_Gadget_TFT_h
