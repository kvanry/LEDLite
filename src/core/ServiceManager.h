#ifndef SERVICE_MANAGER_H
#define SERVICE_MANAGER_H

#include <vector>
#include <memory>
#include "../services/Service.h"

class ServiceManager {
public:
    static ServiceManager& getInstance() {
        static ServiceManager instance;
        return instance;
    }

    /**
     * @brief Add a service to the manager.
     * @param service Shared pointer to the service.
     */
    void addService(std::shared_ptr<Service> service) {
        services.push_back(service);
    }

    /**
     * @brief Initialize all services.
     * @return true if all services started successfully.
     */
    bool beginAll() {
        bool success = true;
        for (auto& service : services) {
            if (!service->begin()) {
                success = false;
            }
        }
        return success;
    }

    /**
     * @brief Run the loop method for all services.
     */
    void loopAll() {
        for (auto& service : services) {
            service->loop();
        }
    }

    void reset() {
        services.clear();
    }

    /**
     * @brief Get a service by type.
     * @tparam T The class of the service.
     * @return Shared pointer to the service, or nullptr if not found.
     */
    template<typename T>
    std::shared_ptr<T> getService() {
        for (auto& service : services) {
            auto s = std::dynamic_pointer_cast<T>(service);
            if (s) return s;
        }
        return nullptr;
    }

private:
    ServiceManager() = default;
    ServiceManager(const ServiceManager&) = delete;
    ServiceManager& operator=(const ServiceManager&) = delete;

    std::vector<std::shared_ptr<Service>> services;
};

#endif // SERVICE_MANAGER_H
