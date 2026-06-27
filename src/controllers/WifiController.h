#ifndef WIFI_CONTROLLER_H
#define WIFI_CONTROLLER_H

#include "Controller.h"
#include "../services/WifiService.h"

class WifiController : public Controller {
public:
    explicit WifiController(WifiService& wifiService);
    void registerEndpoints(ApiService& apiService) override;

private:
    void handleGetSettings();
    void handlePostSettings();

    WifiService& _wifiService;
    ApiService* _api = nullptr;
};

#endif // WIFI_CONTROLLER_H
