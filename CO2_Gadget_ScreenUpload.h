// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_ScreenUpload_h
#define CO2_Gadget_ScreenUpload_h

// Web API to install, read and delete the files of the screens. Documented in docs/api-reference.md.
// Everything here runs in the task of the web server.

#include <esp_rom_crc.h>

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

int getRequestedScreen(AsyncWebServerRequest *request) {
    if (!request->hasParam("screen")) return -1;
    const String &name = request->getParam("screen")->value();
    for (uint8_t i = 0; i < DISPLAY_SCREENS; i++) {
        if (name == screenFileNames[i]) return i;
    }
    return -1;
}

void sendScreenResult(AsyncWebServerRequest *request, int code, const char *error = nullptr, int wrongItem = -1) {
    String json = error ? String("{\"ok\":false,\"error\":\"") + error + "\"" : String("{\"ok\":true");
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
const char *installScreenFile(uint8_t screenId, int &wrongItem) {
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
    free(screen);
    if (error != nullptr) return error;
    if (!finishScreenInstall(screenId) || !SPIFFS.rename(SCREEN_UPLOAD_PATH, getScreenFilePath(screenId, true)) || !finishScreenInstall(screenId)) return "write";
    return nullptr;
}

void uploadScreenFile(AsyncWebServerRequest *request) {
    const int screenId = getRequestedScreen(request);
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
        code = isStorage ? 507 : (error == screenFileNoMemory) ? 503 : 400;
    }
    if (error == nullptr) screenFilesChanged = true;
    Serial.printf("-->[WEBS] Screen file for %s: %s\n", screenFileNames[screenId], error ? error : "installed");
    sendScreenResult(request, code, error, error ? wrongItem : -1);
}

void initScreenUpload() {
    // Each address also matches the ones below it, so /api/screens goes last
    server.on("/api/screens/upload", HTTP_POST, uploadScreenFile, nullptr, receiveScreenFile);

    server.on("/api/screens/delete", HTTP_POST, [](AsyncWebServerRequest *request) {
        const int screenId = getRequestedScreen(request);
        if (isRequestFromOtherSite(request)) return sendScreenResult(request, 403, "origin");
        if (screenId < 0) return sendScreenResult(request, 400, "screen");
        finishScreenInstall(screenId);
        const String path = getScreenFilePath(screenId, false);
        const bool deleted = !SPIFFS.exists(path) || SPIFFS.remove(path);
        screenFilesChanged = true;
        sendScreenResult(request, deleted ? 200 : 507, deleted ? nullptr : "write");
    });

    server.on("/api/screens/file", HTTP_GET, [](AsyncWebServerRequest *request) {
        const int screenId = getRequestedScreen(request);
        if (screenId < 0) return sendScreenResult(request, 400, "screen");
        finishScreenInstall(screenId);
        const String path = getScreenFilePath(screenId, false);
        if (!SPIFFS.exists(path)) return sendScreenResult(request, 404, "screen");
        // A file response takes about 13 KB of memory, and the page asks for all the screens while it loads
        String json;
        File file = SPIFFS.open(path);
        json.reserve(file.size());
        while (file.available()) json += (char)file.read();
        file.close();
        AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
        response->addHeader("Cache-Control", "no-store");
        request->send(response);
    });

    server.on("/api/screens", HTTP_GET, [](AsyncWebServerRequest *request) {
        const size_t used = SPIFFS.usedBytes() + SCREEN_UPLOAD_MIN_FREE;
        const size_t available = (SPIFFS.totalBytes() > used) ? SPIFFS.totalBytes() - used : 0;
        String json = "{\"display\":\"tft\",\"size\":[" + String(SCREEN_W) + "," + String(SCREEN_H) + "],\"maxSize\":" + String(SCREEN_FILE_MAX_SIZE);
        json += ",\"available\":" + String(available) + ",\"lowPower\":" + ((deepSleepData.lowPowerMode != HIGH_PERFORMANCE) ? "true" : "false") + ",\"screens\":[";
        for (uint8_t i = 0; i < DISPLAY_SCREENS; i++) {
            finishScreenInstall(i);
            size_t size = 0;
            const String path = getScreenFilePath(i, false);
            if (SPIFFS.exists(path)) {
                File file = SPIFFS.open(path);
                size = file.size();
                file.close();
            }
            json += String(i ? "," : "") + "{\"screen\":\"" + screenFileNames[i] + "\",\"bytes\":" + String(size) + "}";
        }
        request->send(200, "application/json", json + "]}");
    });

    server.on("/screens.html", HTTP_GET, [](AsyncWebServerRequest *request) {
        serveGzippedFile(request, "/screens.html.gz", "text/html");
    });

    server.on("/screens.js", HTTP_GET, [](AsyncWebServerRequest *request) {
        serveGzippedFile(request, "/screens.js.gz", "application/javascript");
    });
}

#endif  // CO2_Gadget_ScreenUpload_h
