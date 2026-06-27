#ifndef UNIT_TEST
#include <Arduino.h>
#include "core/ServiceManager.h"
#include "core/Logger.h"
#include "services/SettingsService.h"
#include "services/WifiService.h"
#include "services/ApiService.h"
#include "services/LedService.h"

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Logger::i("Main", "CLEDESP Starting...");
    
    // Initialize Settings Service
    auto settings = std::make_shared<SettingsService>();
    ServiceManager::getInstance().addService(settings);
    
    // Initialize Wifi Service
    auto wifi = std::make_shared<WifiService>(settings);
    ServiceManager::getInstance().addService(wifi);
    
    // Initialize LED Service
    auto led = std::make_shared<LedService>(settings);
    ServiceManager::getInstance().addService(led);
    
    // Initialize API Service
    auto api = std::make_shared<ApiService>();
    ServiceManager::getInstance().addService(api);
    
    if (ServiceManager::getInstance().beginAll()) {
        Logger::i("Main", "All services started successfully");
    } else {
        Logger::e("Main", "Failed to start some services");
    }

    // Example usage:
    int bootCount = settings->get<int>("boot_count", 0);
    settings->set("boot_count", bootCount + 1);
    Logger::i("Main", "Boot count: %d", bootCount + 1);
}

void loop() {
    ServiceManager::getInstance().loopAll();
}
#endif