#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "../services/ApiService.h"

class Controller {
public:
    virtual ~Controller() = default;
    virtual void registerEndpoints(ApiService& apiService) = 0;
};

#endif // CONTROLLER_H
