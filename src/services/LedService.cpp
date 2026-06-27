#include "LedService.h"
#include "../core/Logger.h"
#include "../core/ServiceManager.h"
#include "ApiService.h"
#include "../controllers/LedController.h"
#include <algorithm>
#include <memory>

#ifndef NATIVE
#include <Arduino.h>
#else
#include <chrono>
// Mock millis() if not already defined (WifiService.cpp might have it but it's local there)
static unsigned long get_millis() {
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
}
#define millis get_millis
#endif

#ifndef NATIVE
// Specialized wrapper for NeoPixelBus
template<typename T_METHOD, typename T_FEATURE>
class NeoPixelBusWrapper : public BusInterface {
public:
    NeoPixelBusWrapper(uint16_t pixelCount, uint8_t pin) 
        : _bus(pixelCount, pin) {}
    
    void begin() override { _bus.Begin(); }
    void show() override { 
        if (_bus.CanShow()) {
            _bus.Show(); 
        }
    }
    void setPixelColor(uint16_t index, uint8_t r, uint8_t g, uint8_t b) override {
        _bus.SetPixelColor(index, RgbColor(r, g, b));
    }
    uint16_t getPixelCount() const override { return _bus.PixelCount(); }

private:
    NeoPixelBus<T_FEATURE, T_METHOD> _bus;
};

// Factory to create bus based on pin and type
std::unique_ptr<BusInterface> createBus(uint8_t pin, uint16_t pixelCount, LedType type) {
    // For now, we use NeoEsp32I2s1800KbpsMethod as it's generally good for ESP32
    // We only support WS2811 (GRB/RGB) as requested
    
    // Note: NeoPixelBus requires pin to be known at compile time for some methods, 
    // but NeoEsp32I2s1800KbpsMethod allows dynamic pins on ESP32.
    
    // We use NeoGrbFeature for now, Prop's colorOrder will handle the mapping if needed, 
    // but NeoPixelBus features also handle it.
    
    return std::unique_ptr<BusInterface>(new NeoPixelBusWrapper<NeoEsp32I2s1800KbpsMethod, NeoGrbFeature>(pixelCount, pin));
}
#else
class MockBus : public BusInterface {
public:
    MockBus(uint16_t pixelCount) : _pixelCount(pixelCount) {}
    void begin() override {}
    void show() override {}
    void setPixelColor(uint16_t index, uint8_t r, uint8_t g, uint8_t b) override {}
    uint16_t getPixelCount() const override { return _pixelCount; }
private:
    uint16_t _pixelCount;
};
#endif

LedService::LedService(std::shared_ptr<SettingsService> settingsService) 
    : _settingsService(settingsService) {}

LedService::~LedService() = default;

bool LedService::begin() {
    Logger::i("Led", "Initializing LED Service");
    loadSettings();

    auto api = ServiceManager::getInstance().getService<ApiService>();
    if (api) {
        _controller = std::unique_ptr<LedController>(new LedController(*this));
        _controller->registerEndpoints(*api);
    }

    initBuses();
    return true;
}

void LedService::loop() {
    if (millis() - _lastRenderTime >= 33) { // ~30 FPS
        _lastRenderTime = millis();
        render();
        updateBuses();
        _frameCounter++;
    }
}

void LedService::setProps(const std::vector<Prop>& props) {
    _props = props;
    saveSettings();
}

void LedService::setPorts(const std::vector<Port>& ports) {
    _ports = ports;
    saveSettings();
    initBuses(); // Re-init buses if ports change
}

void LedService::render() {
    // Chase of Red, Green, Blue down all props
    int chaseLength = 3;
    
    for (const auto& port : _ports) {
        // Find bus for this port (assuming 1-to-1 mapping for now)
        // In a real implementation, we might need a more robust mapping.
    }

    // Since we want to send it "down all the props", we should calculate global positions or 
    // just iterate over each prop.
    
    // For each port
    for (size_t portIdx = 0; portIdx < _ports.size(); ++portIdx) {
        if (portIdx >= _buses.size()) continue;
        auto& bus = _buses[portIdx];
        const auto& port = _ports[portIdx];
        
        uint16_t currentBusOffset = 0;
        
        for (const auto& propId : port.propIds) {
            // Find prop
            auto it = std::find_if(_props.begin(), _props.end(), [&](const Prop& p) { return p.id == propId; });
            if (it == _props.end()) continue;
            const Prop& prop = *it;
            
            // Total pixels for this prop including offset and trailing
            uint32_t propTotalPixels = prop.offset + prop.pixelCount + prop.trailing;
            
            for (uint32_t i = 0; i < propTotalPixels; ++i) {
                uint32_t globalIdx = i + (_frameCounter / 2); // Slow down the chase
                uint8_t r = 0, g = 0, b = 0;
                
                if (i >= prop.offset && i < prop.offset + prop.pixelCount) {
                    // This is an actual LED
                    int colorIdx = globalIdx % 3;
                    uint8_t baseR = 0, baseG = 0, baseB = 0;
                    if (colorIdx == 0) baseR = 255;
                    else if (colorIdx == 1) baseG = 255;
                    else baseB = 255;

                    r = (uint16_t(baseR) * prop.brightness) / 255;
                    g = (uint16_t(baseG) * prop.brightness) / 255;
                    b = (uint16_t(baseB) * prop.brightness) / 255;
                } else {
                    // Offset or Trailing - blank
                }
                
                if (currentBusOffset + i < bus->getPixelCount()) {
                    bus->setPixelColor(currentBusOffset + i, r, g, b);
                }
            }
            currentBusOffset += propTotalPixels;
        }
    }
}

void LedService::loadSettings() {
    _props = _settingsService->get<std::vector<Prop>>("props", {});
    _ports = _settingsService->get<std::vector<Port>>("ports", {});
    Logger::i("Led", "Loaded %d props and %d ports", _props.size(), _ports.size());
}

void LedService::saveSettings() {
    _settingsService->set("props", _props);
    _settingsService->set("ports", _ports);
}

void LedService::initBuses() {
    _buses.clear();
    for (const auto& port : _ports) {
        uint32_t totalPixels = 0;
        for (const auto& propId : port.propIds) {
            auto it = std::find_if(_props.begin(), _props.end(), [&](const Prop& p) { return p.id == propId; });
            if (it != _props.end()) {
                totalPixels += it->offset + it->pixelCount + it->trailing;
            }
        }
        
        Logger::i("Led", "Initializing Port on pin %d with %d pixels", port.pin, totalPixels);
        _buses.push_back(platformCreateBus(port.pin, totalPixels));
    }
    
    for (auto& bus : _buses) {
        bus->begin();
    }
}

void LedService::updateBuses() {
    for (auto& bus : _buses) {
        bus->show();
    }
}

std::unique_ptr<BusInterface> LedService::platformCreateBus(uint8_t pin, uint32_t totalPixels) {
#ifndef NATIVE
    return createBus(pin, totalPixels, LedType::WS2811);
#else
    return std::unique_ptr<BusInterface>(new MockBus(totalPixels));
#endif
}
