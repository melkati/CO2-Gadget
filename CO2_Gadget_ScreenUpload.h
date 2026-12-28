// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_ScreenUpload_h
#define CO2_Gadget_ScreenUpload_h

// Web API of the screens: list them, and install, read and delete the ones in JSON files. Documented in
// docs/api-reference.md. Everything here runs in the task of the web server.

#include <esp_rom_crc.h>

#ifdef SUPPORT_SCREEN_FILES
// An upload is written to a file of its own, read back and checked. Only then it takes the place of the installed one:
// 1. it is renamed to <name>.new, which is always complete and goes before <name>.json (getScreenFilePath)
// 2. <name>.json is deleted, and <name>.new gets its name
// So a power cut at any moment leaves the old file or the new one.
#define SCREEN_UPLOAD_PATH "/screens/upload.tmp"
#define SCREEN_UPLOAD_MIN_FREE 8192  // Bytes to leave free: SPIFFS gets slow and fails when it is almost full

struct {
    AsyncWebServerRequest *owner;  // Only one upload at a time
    File file;
    uint32_t crc;
    const char *error;
} screenUpload;

// Pages of other sites can send requests to the device through the browser, which says where they come from
bool isRequestFromOtherSite(AsyncWebServerRequest *request) {
    if (!request->hasHeader("Origin")) return false;  // Not from a browser
    const String &origin = request->header("Origin");
    const int start = origin.indexOf("://");
    return (start < 0) || !origin.substring(start + 3).equalsIgnoreCase(request->host());
}

#define SCREEN_NEW DISPLAY_SCREENS  // Asked with "new": the first place without a file

// Only the places of the installed screens. Returns -1 with any other name
int getRequestedScreen(AsyncWebServerRequest *request) {
    if (!request->hasParam("screen")) return -1;
    const String &name = request->getParam("screen")->value();
    if (name == "new") return SCREEN_NEW;
    const uint8_t screen = findScreen(name);
    return ((screen >= BUILT_IN_SCREENS) && (screen != SCREEN_NONE)) ? screen : -1;
}

void sendScreenResult(AsyncWebServerRequest *request, int code, const char *error = nullptr, int wrongItem = -1, int screenId = -1) {
    String json = error ? String("{\"ok\":false,\"error\":\"") + error + "\"" : String("{\"ok\":true");
    if (screenId >= 0) json += ",\"screen\":\"" + getScreenKey(screenId) + "\"";
    if (wrongItem >= 0) json += ",\"item\":" + String(wrongItem + 1);
    request->send(code, "application/json", json + "}");
}

// Ends an installation that was cut short after the check
bool finishScreenInstall(uint8_t screenId) {
    const String path = getScreenFilePath(screenId, false);
    const String newPath = getScreenFilePath(screenId, true);
    if (!SPIFFS.exists(newPath)) return true;
    if (SPIFFS.exists(path)) SPIFFS.remove(path);
    return SPIFFS.rename(newPath, path);
}

// Keeps the order of the screens and the normal one. Not putPreferences(), which writes everything
void saveScreenList() {
    Preferences storage;  // The global one may be in use in the main loop
    if (!storage.begin("CO2-Gadget", false)) return;
    storage.putString("scrList", getScreenList());
    storage.putUChar("dispScreen", displayNormalScreen);
    storage.end();
}

// A new screen goes after the others, with the usual time
void addToScreenList(uint8_t screenId) {
    const String key = getScreenKey(screenId) + ':';
    String list = ',' + getScreenList() + ',';
    const int start = list.indexOf(',' + key) + 1;
    list.remove(start, list.indexOf(',', start) + 1 - start);
    setScreenList(list + key + String(SCREEN_SECONDS));
    saveScreenList();
}

void endScreenUpload() {
    screenUpload.owner = nullptr;
    screenUpload.file.close();
    if (SPIFFS.exists(SCREEN_UPLOAD_PATH)) SPIFFS.remove(SCREEN_UPLOAD_PATH);
}

// Called with each part of the body, before the request itself and before the middleware
void receiveScreenFile(AsyncWebServerRequest *request, uint8_t *data, size_t length, size_t index, size_t total) {
    if ((index == 0) && (screenUpload.owner == nullptr)) {
        // Nothing is stored in these cases. uploadScreenFile() gives the reason
        if (isRequestFromOtherSite(request) || (getRequestedScreen(request) < 0) || (total > SCREEN_FILE_MAX_SIZE)) return;
        endScreenUpload();
        screenUpload.owner = request;
        screenUpload.crc = 0;
        screenUpload.error = nullptr;
        // Only for connections that are cut before the end: later, the middleware sets its own function
        request->onDisconnect([request]() {
            if (screenUpload.owner == request) endScreenUpload();
        });
        if (SPIFFS.totalBytes() < SPIFFS.usedBytes() + total + SCREEN_UPLOAD_MIN_FREE) {
            screenUpload.error = "space";
        } else {
            screenUpload.file = SPIFFS.open(SCREEN_UPLOAD_PATH, FILE_WRITE);
        }
    }
    if ((screenUpload.owner != request) || (screenUpload.error != nullptr)) return;
    if (screenUpload.file.write(data, length) != length) screenUpload.error = "write";
    screenUpload.crc = esp_rom_crc32_le(screenUpload.crc, data, length);
}

// Checks the file received and puts it in its place. Returns nullptr, or what is wrong
const char *installScreenFile(int &screenId, int &wrongItem) {
    // What was stored, not what was received: a write can go wrong without an error
    uint32_t crc = 0;
    File file = SPIFFS.open(SCREEN_UPLOAD_PATH);
    uint8_t buffer[128];
    while (file && file.available()) {
        const size_t length = file.read(buffer, sizeof(buffer));
        if (length == 0) break;
        crc = esp_rom_crc32_le(crc, buffer, length);
    }
    file.close();
    if (crc != screenUpload.crc) return "write";

    ScreenFile *screen = nullptr;
    const char *error = readScreenFile(SCREEN_UPLOAD_PATH, screen, wrongItem);
    if (error == nullptr) {
        wrongItem = -1;
        if (screenId == SCREEN_NEW) {
            screenId = BUILT_IN_SCREENS;
            while ((screenId < DISPLAY_SCREENS) && isScreenInstalled(screenId)) screenId++;
        }
        if (screenId == DISPLAY_SCREENS) {
            error = "full";
        } else {
            const bool isNew = !isScreenInstalled(screenId);
            const bool isStored = finishScreenInstall(screenId) && SPIFFS.rename(SCREEN_UPLOAD_PATH, getScreenFilePath(screenId, true)) && finishScreenInstall(screenId);
            if (!isStored) error = "write";
            setInstalledScreen(screenId, isStored ? screen : nullptr);
            if (isStored && isNew) addToScreenList(screenId);
        }
    }
    free(screen);
    return error;
}

void uploadScreenFile(AsyncWebServerRequest *request) {
    int screenId = getRequestedScreen(request);
    if (isRequestFromOtherSite(request)) return sendScreenResult(request, 403, "origin");
    if (screenId < 0) return sendScreenResult(request, 400, "screen");
    if (request->contentLength() > SCREEN_FILE_MAX_SIZE) return sendScreenResult(request, 413, "file size");
    if (screenUpload.owner != request) {
        if (screenUpload.owner != nullptr) return sendScreenResult(request, 503, "busy");
        return sendScreenResult(request, 400, "file size");  // Without a body, or sent as a form
    }
    screenUpload.file.close();
    int wrongItem = -1;
    const char *error = screenUpload.error ? screenUpload.error : installScreenFile(screenId, wrongItem);
    endScreenUpload();
    int code = 200;
    if (error != nullptr) {
        const bool isStorage = (strcmp(error, "space") == 0) || (strcmp(error, "write") == 0);
        if (isStorage) screenFilesChanged = true;  // It may have failed after deleting the old file
        code = isStorage ? 507 : (error == screenFileNoMemory) ? 503 : (strcmp(error, "full") == 0) ? 409 : 400;
        Serial.printf("-->[WEBS] Screen file not installed: %s\n", error);
        return sendScreenResult(request, code, error, wrongItem);
    }
    screenFilesChanged = shouldRedrawDisplay = true;
    Serial.printf("-->[WEBS] Screen file %s installed\n", getScreenKey(screenId).c_str());
    sendScreenResult(request, code, nullptr, -1, screenId);
}

void addScreenFileInfo(JsonObject info, uint8_t screenId) {
    finishScreenInstall(screenId);
    File file = SPIFFS.open(getScreenFilePath(screenId, false));
    info["bytes"] = file.size();
    static const char *const names[] = {"id", "name", "author", "license"};
    JsonDocument wanted, content;
    for (const char *name : names) wanted[name] = true;
    deserializeJson(content, file, DeserializationOption::Filter(wanted));
    file.close();
    for (const char *name : names) {
        if (content[name].is<const char *>()) info[name] = content[name];
    }
}
#endif  // SUPPORT_SCREEN_FILES

// The screens in their order, and the settings of the carousel
void sendScreenList(AsyncWebServerRequest *request) {
    static const char *const titles[BUILT_IN_SCREENS] = {"Main", "Climate", "Particles", "Summary", "Chart"};
    JsonDocument doc;
    doc["display"] = SCREEN_DISPLAY;
    doc["size"][0] = SCREEN_W;
    doc["size"][1] = SCREEN_H;
    doc["lowPower"] = deepSleepData.lowPowerMode != HIGH_PERFORMANCE;
    doc["maxInstalled"] = USER_SCREENS;
#ifdef SUPPORT_SCREEN_FILES
    const size_t used = SPIFFS.usedBytes() + SCREEN_UPLOAD_MIN_FREE;
    doc["format"] = SCREEN_FILE_FORMAT;
    doc["maxSize"] = SCREEN_FILE_MAX_SIZE;
    doc["available"] = (SPIFFS.totalBytes() > used) ? SPIFFS.totalBytes() - used : 0;
#endif
    doc["normal"] = getScreenKey(displayNormalScreen);
    doc["returnTime"] = displayReturnTime;
    doc["carousel"] = displayCarousel;
    doc["stayOnCO2"] = carouselStayOnCO2;
    doc["minSeconds"] = SCREEN_MIN_SECONDS;
    JsonArray screens = doc["screens"].to<JsonArray>();
    for (const ScreenUse &use : screenList) {
        const bool isBuiltIn = use.id < BUILT_IN_SCREENS;
#ifdef SUPPORT_SCREEN_FILES
        if (!isBuiltIn && !isScreenInstalled(use.id)) continue;
#else
        if (use.id == SCREEN_CHART) continue;
#endif
        JsonObject info = screens.add<JsonObject>();
        info["screen"] = getScreenKey(use.id);
        info["builtIn"] = isBuiltIn;
        info["shown"] = use.seconds != SCREEN_HIDDEN;
        info["seconds"] = (use.seconds == SCREEN_HIDDEN) ? SCREEN_SECONDS : use.seconds;
        info["available"] = isScreenAvailable(use.id);
        if (isBuiltIn) info["name"] = titles[use.id];
#ifdef SUPPORT_SCREEN_FILES
        if (!isBuiltIn) addScreenFileInfo(info, use.id);
#endif
    }
    String json;
    serializeJson(doc, json);
    request->send(200, "application/json", json);
}

void initScreenUpload() {
#ifdef SUPPORT_SCREEN_FILES
    // Each address also matches the ones below it, so /api/screens goes last
    server.on("/api/screens/upload", HTTP_POST, uploadScreenFile, nullptr, receiveScreenFile);

    server.on("/api/screens/delete", HTTP_POST, [](AsyncWebServerRequest *request) {
        const int screenId = getRequestedScreen(request);
        if (isRequestFromOtherSite(request)) return sendScreenResult(request, 403, "origin");
        if ((screenId < 0) || (screenId == SCREEN_NEW)) return sendScreenResult(request, 400, "screen");
        finishScreenInstall(screenId);
        const String path = getScreenFilePath(screenId, false);
        const bool deleted = !SPIFFS.exists(path) || SPIFFS.remove(path);
        if (deleted) {
            setInstalledScreen(screenId, nullptr);
            if ((displayNormalScreen == screenId) && setNormalScreen(SCREEN_MAIN)) saveScreenList();
        }
        screenFilesChanged = shouldRedrawDisplay = true;
        sendScreenResult(request, deleted ? 200 : 507, deleted ? nullptr : "write");
    });

    server.on("/api/screens/file", HTTP_GET, [](AsyncWebServerRequest *request) {
        const int screenId = getRequestedScreen(request);
        if ((screenId < 0) || (screenId == SCREEN_NEW)) return sendScreenResult(request, 400, "screen");
        finishScreenInstall(screenId);
        const String path = getScreenFilePath(screenId, false);
        if (!SPIFFS.exists(path)) return sendScreenResult(request, 404, "screen");
        // A file response takes about 13 KB of memory
        String json;
        File file = SPIFFS.open(path);
        json.reserve(file.size());
        while (file.available()) json += (char)file.read();
        file.close();
        AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
        response->addHeader("Cache-Control", "no-store");
        request->send(response);
    });

#endif

    server.on("/api/screens", HTTP_GET, sendScreenList);

    server.on("/screens.html", HTTP_GET, [](AsyncWebServerRequest *request) {
        serveGzippedFile(request, "/screens.html.gz", "text/html");
    });

    server.on("/screens.js", HTTP_GET, [](AsyncWebServerRequest *request) {
        serveGzippedFile(request, "/screens.js.gz", "application/javascript");
    });
}

#endif  // CO2_Gadget_ScreenUpload_h
