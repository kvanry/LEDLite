#include "LedController.h"
#include <ArduinoJson.h>

LedController::LedController(LedService& ledService) : _ledService(ledService) {}

void LedController::registerEndpoints(ApiService& apiService) {
    _api = &apiService;

    _api->addRoute("/api/props", HTTP_GET, [this]() { handleGetProps(); });
    _api->addRoute("/api/props", HTTP_POST, [this]() { handlePostProps(); });
    _api->addRoute("/api/ports", HTTP_GET, [this]() { handleGetPorts(); });
    _api->addRoute("/api/ports", HTTP_POST, [this]() { handlePostPorts(); });
}

void LedController::handleGetProps() {
    auto props = _ledService.getProps();
    JsonDocument doc;
    doc.set(props);
    _api->sendJson(200, doc);
}

void LedController::handlePostProps() {
    std::string body = _api->getRequestBody();
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, body);

    if (error) {
        JsonDocument errorDoc;
        errorDoc["error"] = "Invalid JSON";
        _api->sendJson(400, errorDoc);
        return;
    }

    std::vector<Prop> props;
    if (doc.is<JsonArray>()) {
        props = doc.as<std::vector<Prop>>();
    }

    _ledService.setProps(props);

    JsonDocument successDoc;
    successDoc["status"] = "success";
    _api->sendJson(200, successDoc);
}

void LedController::handleGetPorts() {
    auto ports = _ledService.getPorts();
    JsonDocument doc;
    doc.set(ports);
    _api->sendJson(200, doc);
}

void LedController::handlePostPorts() {
    std::string body = _api->getRequestBody();
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, body);

    if (error) {
        JsonDocument errorDoc;
        errorDoc["error"] = "Invalid JSON";
        _api->sendJson(400, errorDoc);
        return;
    }

    std::vector<Port> ports;
    if (doc.is<JsonArray>()) {
        ports = doc.as<std::vector<Port>>();
    }

    _ledService.setPorts(ports);

    JsonDocument successDoc;
    successDoc["status"] = "success";
    _api->sendJson(200, successDoc);
}
