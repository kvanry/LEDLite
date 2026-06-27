#include "ApiService.h"
#include "../core/Logger.h"
#ifndef NATIVE
#include <LittleFS.h>
#include "web_index.h"
#endif

ApiService::ApiService(int port) : _port(port) {
    platformInit();
}

bool ApiService::begin() {
    Logger::i("Api", "Starting API server on port %d", _port);
    platformBegin();
    return true;
}

void ApiService::loop() {
    platformLoop();
}

void ApiService::addRoute(const std::string& path, HTTPMethod method, Handler handler) {
    Logger::d("Api", "Adding route: %s", path.c_str());
    platformAddRoute(path, method, handler);
}

void ApiService::sendJson(int code, const JsonVariantConst& json) {
    platformSendJson(code, json);
}

std::string ApiService::getRequestBody() {
    return platformGetRequestBody();
}

void ApiService::platformInit() {
#ifndef NATIVE
    _server = std::unique_ptr<WebServer>(new WebServer(_port));
#endif
}

void ApiService::platformBegin() {
#ifndef NATIVE
    _server->on("/", HTTP_GET, [this]() {
        // 2. Try embedded version (fallback if LittleFS is missing or empty)
        if (WEB_INDEX_GZ_LEN > 0) {
            _server->sendHeader("Content-Encoding", "gzip");
            _server->send_P(200, "text/html", (const char*)WEB_INDEX_GZ, WEB_INDEX_GZ_LEN);
            return;
        }

        // 3. Try LittleFS plain
        if (LittleFS.exists("/index.html")) {
            File file = LittleFS.open("/index.html", "r");
            if (file) {
                _server->streamFile(file, "text/html");
                file.close();
                return;
            }
        }

        String msg = "Index not found. ";
        if (!LittleFS.begin()) {
            msg += "LittleFS mount failed.";
        } else {
            msg += "Files found: ";
            File root = LittleFS.open("/");
            File file = root.openNextFile();
            while (file) {
                msg += String(file.name()) + " (" + String(file.size()) + "), ";
                file = root.openNextFile();
            }
        }
        _server->send(404, "text/plain", msg);
    });
    _server->begin();
#else
    _routes.push_back({"/", HTTP_GET, []() {}});
#endif
}

void ApiService::platformLoop() {
#ifndef NATIVE
    _server->handleClient();
#endif
}

void ApiService::platformAddRoute(const std::string& path, HTTPMethod method, Handler handler) {
#ifndef NATIVE
    _server->on(path.c_str(), method, handler);
#else
    _routes.push_back({path, method, handler});
#endif
}

void ApiService::platformSendJson(int code, const JsonVariantConst& json) {
#ifndef NATIVE
    String response;
    serializeJson(json, response);
    _server->send(code, "application/json", response);
#else
    serializeJson(json, _lastJsonResponse);
#endif
}

std::string ApiService::platformGetRequestBody() {
#ifndef NATIVE
    return _server->arg("plain").c_str();
#else
    return _mockRequestBody;
#endif
}
