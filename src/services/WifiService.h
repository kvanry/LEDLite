#ifndef WIFI_SERVICE_H
#define WIFI_SERVICE_H

#include "Service.h"
#include "SettingsService.h"
#include "../models/WifiSettings.h"
#include <memory>

class WifiController;

enum class StaState {
    CONNECTED,
    DISCONNECTED,
    CONNECTING,
};

enum class ApState {
    RUNNING,
    STOPPED,
};

class WifiService : public Service {
public:
    explicit WifiService(std::shared_ptr<SettingsService> settingsService);
    virtual ~WifiService();
    bool begin() override;
    void loop() override;
    const char* getName() const override { return "WifiService"; }

    WifiSettings getSettings() const { return _settings; }
    void setSettings(const WifiSettings& settings);

    void rectify();

#ifdef NATIVE
    static void mockWifiConnect();
    static void mockWifiDisconnect();
    static void mockWifiReset();
#endif

    StaState getStaState() const { return _staState; }
    ApState getApState() const { return _apState; }
    bool isApActive() const { return _apState == ApState::RUNNING; }
    bool isStaConnecting() const { return _staState == StaState::CONNECTING; }
    bool isStaConnected() const { return _staState == StaState::CONNECTED; }

private:
    void startAP();
    void stopAP();
    void connectSTA();
    void updateState();

    // Platform abstractions
    static void platformInit();

    void disconnectSta();

    static bool platformHandleAPStart();

    static void platformHandleAPStop();

    static void platformHandleSTAConnect();

    std::shared_ptr<SettingsService> _settingsService;
    std::unique_ptr<WifiController> _controller;
    WifiSettings _settings;
    std::string _attemptingSsid;
    unsigned long _staStartTime = 0;
    StaState _staState = StaState::DISCONNECTED;
    ApState _apState = ApState::STOPPED;
};

#endif // WIFI_SERVICE_H
