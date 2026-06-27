#ifndef LED_CONTROLLER_H
#define LED_CONTROLLER_H

#include "Controller.h"
#include "../services/LedService.h"

class LedController : public Controller {
public:
    explicit LedController(LedService& ledService);
    void registerEndpoints(ApiService& apiService) override;

private:
    void handleGetProps();
    void handlePostProps();
    void handleGetPorts();
    void handlePostPorts();

    LedService& _ledService;
    ApiService* _api = nullptr;
};

#endif // LED_CONTROLLER_H
