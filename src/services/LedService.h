#ifndef LED_SERVICE_H
#define LED_SERVICE_H

#include "Service.h"
#include "SettingsService.h"
#include "../models/Prop.h"
#include "../models/Port.h"
#include <vector>
#include <memory>
#include <map>

#ifndef NATIVE
#include <NeoPixelBus.h>
#endif

class BusInterface {
public:
    virtual ~BusInterface() = default;
    virtual void begin() = 0;
    virtual void show() = 0;
    virtual void setPixelColor(uint16_t index, uint8_t r, uint8_t g, uint8_t b) = 0;
    virtual uint16_t getPixelCount() const = 0;
};

class LedService : public Service {
public:
    explicit LedService(std::shared_ptr<SettingsService> settingsService);
    virtual ~LedService();
    bool begin() override;
    void loop() override;
    const char* getName() const override { return "LedService"; }

    void setProps(const std::vector<Prop>& props);
    std::vector<Prop> getProps() const { return _props; }

    void setPorts(const std::vector<Port>& ports);
    std::vector<Port> getPorts() const { return _ports; }

    void render();

private:
    void loadSettings();
    void saveSettings();
    void initBuses();
    void updateBuses();
    std::unique_ptr<BusInterface> platformCreateBus(uint8_t pin, uint32_t totalPixels);

    std::shared_ptr<SettingsService> _settingsService;
    std::unique_ptr<class LedController> _controller;
    std::vector<Prop> _props;
    std::vector<Port> _ports;
    std::vector<std::unique_ptr<BusInterface>> _buses;

    unsigned long _lastRenderTime = 0;
    uint32_t _frameCounter = 0;
};

#endif // LED_SERVICE_H
