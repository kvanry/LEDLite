#ifndef API_SERVICE_H
#define API_SERVICE_H

#include "Service.h"
#include <memory>
#include <string>
#include <functional>
#include <ArduinoJson.h>

#ifndef NATIVE
#include <WebServer.h>
#else
// Mock some types for native
enum HTTPMethod { HTTP_GET, HTTP_POST, HTTP_PUT, HTTP_DELETE, HTTP_OPTIONS };
#endif

class ApiService : public Service {
public:
    explicit ApiService(int port = 80);
    bool begin() override;
    void loop() override;
    const char* getName() const override { return "ApiService"; }

    typedef std::function<void()> Handler;

    void addRoute(const std::string& path, HTTPMethod method, Handler handler);

    void sendJson(int code, const JsonVariantConst& json);
    std::string getRequestBody();

    // Platform abstractions
    void platformInit();
    void platformBegin();
    void platformLoop();
    void platformAddRoute(const std::string& path, HTTPMethod method, Handler handler);
    void platformSendJson(int code, const JsonVariantConst& json);
    std::string platformGetRequestBody();

#ifdef NATIVE
    struct Route {
        std::string path;
        HTTPMethod method;
        Handler handler;
    };
    const std::vector<Route>& getRoutes() const { return _routes; }
    void setMockRequestBody(const std::string& body) { _mockRequestBody = body; }
    std::string getLastJsonResponse() const { return _lastJsonResponse; }
#endif

private:
#ifndef NATIVE
    std::unique_ptr<WebServer> _server;
#else
    std::vector<Route> _routes;
    std::string _mockRequestBody;
    std::string _lastJsonResponse;
#endif
    int _port;
};

#endif // API_SERVICE_H
