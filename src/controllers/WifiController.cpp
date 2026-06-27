#include "WifiController.h"

WifiController::WifiController(WifiService& wifiService) : _wifiService(wifiService) {}

void WifiController::registerEndpoints(ApiService& apiService) {
    _api = &apiService;
    
    _api->addRoute("/api/wifi", HTTP_GET, [this]() { handleGetSettings(); });
    _api->addRoute("/api/wifi", HTTP_POST, [this]() { handlePostSettings(); });
}

void WifiController::handleGetSettings() {
    WifiSettings settings = _wifiService.getSettings();
    JsonDocument doc;
    doc.set(settings);
    _api->sendJson(200, doc);
}

void WifiController::handlePostSettings() {
    std::string body = _api->getRequestBody();
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, body);
    
    if (error) {
        JsonDocument errorDoc;
        errorDoc["error"] = "Invalid JSON";
        _api->sendJson(400, errorDoc);
        return;
    }
    
    WifiSettings settings = _wifiService.getSettings();
    
    if (doc["apSsid"].is<std::string>()) settings.apSsid = doc["apSsid"].as<std::string>();
    if (doc["apPassword"].is<std::string>()) settings.apPassword = doc["apPassword"].as<std::string>();
    if (doc["hideAp"].is<bool>()) settings.hideAp = doc["hideAp"].as<bool>();
    if (doc["staSsid"].is<std::string>()) settings.staSsid = doc["staSsid"].as<std::string>();
    if (doc["staPassword"].is<std::string>()) settings.staPassword = doc["staPassword"].as<std::string>();
    if (doc["staAuthType"].is<int>()) settings.staAuthType = static_cast<WifiAuthType>(doc["staAuthType"].as<int>());
    if (doc["apBehavior"].is<int>()) settings.apBehavior = static_cast<ApBehavior>(doc["apBehavior"].as<int>());
    
    _wifiService.setSettings(settings);
    
    JsonDocument successDoc;
    successDoc["status"] = "success";
    _api->sendJson(200, successDoc);
}
