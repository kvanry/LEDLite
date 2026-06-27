#include "WifiService.h"
#include "ApiService.h"
#include "../core/ServiceManager.h"
#include "../core/Logger.h"
#include "../controllers/WifiController.h"

#ifndef NATIVE
#include <WiFi.h>

#include <utility>
#else
#include <chrono>
#include <string>

unsigned long millis() {
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
}

enum wl_status_t {
    WL_IDLE_STATUS,
    WL_NO_SSID_AVAIL,
    WL_SCAN_COMPLETED,
    WL_CONNECTED,
    WL_CONNECT_FAILED,
    WL_CONNECTION_LOST,
    WL_DISCONNECTED
};

enum wifi_mode_t {
    WIFI_OFF,
    WIFI_STA,
    WIFI_AP,
    WIFI_AP_STA
};

struct IPAddress {
    std::string toString() const { return "192.168.1.1"; }
};

class WiFiClass {
public:
    static wl_status_t status() { return _status; }
    void mode(wifi_mode_t m) { _mode = m; }
    wifi_mode_t getMode() { return _mode; }
    void disconnect(bool w) { _status = WL_DISCONNECTED; }

    void begin(const char *ssid, const char *pass) {
        _status = WL_IDLE_STATUS;
        _targetSsid = ssid;
        _ssid = "";
    }

    const char *SSID() { return _ssid.c_str(); }
    void softAP(const char *ssid, const char *pass, int ch, bool hid) { _apSsid = ssid; }
    const char *softAPSSID() { return _apSsid.c_str(); }
    void softAPdisconnect(bool w) { _apSsid = ""; }
    IPAddress localIP() { return IPAddress(); }

    static wl_status_t _status;
    static wifi_mode_t _mode;
    static std::string _ssid;
    static std::string _targetSsid;
    static std::string _apSsid;
};

wl_status_t WiFiClass::_status = WL_DISCONNECTED;
wifi_mode_t WiFiClass::_mode = WIFI_OFF;
std::string WiFiClass::_ssid = "";
std::string WiFiClass::_targetSsid = "";
std::string WiFiClass::_apSsid = "";

WiFiClass WiFi;
#endif

WifiService::WifiService(std::shared_ptr<SettingsService> settingsService)
    : _settingsService(std::move(settingsService)) {
}

WifiService::~WifiService() = default;

bool WifiService::begin() {
    Logger::i("Wifi", "Initializing WiFi Service");
    _settings = _settingsService->get<WifiSettings>("wifi");

    auto api = ServiceManager::getInstance().getService<ApiService>();
    if (api) {
        _controller = std::unique_ptr<WifiController>(new WifiController(*this));
        _controller->registerEndpoints(*api);
    }

    platformInit();
    _staStartTime = millis();

    return true;
}

void WifiService::rectify() {
    if (isStaConnecting() && WiFiClass::status() == WL_CONNECTED) {
        Logger::i("Wifi", "Connected to WiFi: %s", WiFi.SSID().c_str());
        _staState = StaState::CONNECTED;
    } else if (isStaConnected() && WiFiClass::status() != WL_CONNECTED) {
        Logger::i("Wifi", "Disconnected from WiFi");
        _staState = StaState::DISCONNECTED;
    }

    if (_settings.staSsid.empty()) {
        if (isStaConnecting() || isStaConnected()) {
            disconnectSta();
        }
    } else {
        if (!isStaConnected() && !isStaConnecting()) {
            connectSTA();
        } else if ((isStaConnected() && WiFi.SSID() != _settings.staSsid.c_str()) ||
                   (isStaConnecting() && _attemptingSsid != _settings.staSsid)) {
            disconnectSta();
            connectSTA();
        }
    }

    if (_settings.apBehavior == ApBehavior::NEVER_OPEN) {
        if (isApActive()) stopAP();
    } else {
        // (_settings.apBehavior in [ApBehavior::OPEN_ON_FAILURE, ApBehavior::HIDDEN] || _settings.staSsid.empty()) {
        if (
            (_settings.staSsid.empty())
            || (!isStaConnected() && millis() - _staStartTime > 60000 && !isApActive())
        ) {
            startAP();
        } else if (isStaConnected()) {
            stopAP();
        }
        if (isApActive() && WiFi.softAPSSID() != _settings.apSsid.c_str()) {
            stopAP();
            startAP();
        }
    }
}

void WifiService::loop() {
    rectify();
}

void WifiService::startAP() {
    if (isApActive()) return;
    if (_settings.apBehavior == ApBehavior::NEVER_OPEN) {
        Logger::w("Wifi", "startAP called but behavior is NEVER_OPEN");
        return;
    }

    Logger::i("Wifi", "Starting Access Point: %s", _settings.apSsid.c_str());

    const bool hidden = _settings.hideAp || _settings.apBehavior == ApBehavior::HIDDEN;

    if (!WiFi.softAP(_settings.apSsid.c_str(), _settings.apPassword.c_str(), 1, hidden)) {
        Logger::e("Wifi", "Failed to start AP");
        _apState = ApState::STOPPED;
        return;
    }

    if (!platformHandleAPStart()) {
        Logger::e("Wifi", "Failed to start AP");
        _apState = ApState::STOPPED;
    }

    Logger::i("Wifi", "AP started, IP: %s", WiFi.localIP().toString().c_str());
    _apState = ApState::RUNNING;
}

void WifiService::stopAP() {
    if (!isApActive()) return;

    Logger::i("Wifi", "Stopping Access Point");

    WiFi.softAPdisconnect(true);
    platformHandleAPStop();
    _apState = ApState::STOPPED;
}

void WifiService::connectSTA() {
    if (_settings.staSsid.empty()) return;
    _attemptingSsid = _settings.staSsid;

    Logger::i("Wifi", "Connecting to SSID: %s", _settings.staSsid.c_str());
    WiFi.begin(_settings.staSsid.c_str(), _settings.staPassword.c_str());

    platformHandleSTAConnect();

    _staStartTime = millis();
    _staState = StaState::CONNECTING;
}

void WifiService::setSettings(const WifiSettings &settings) {
    _settings = settings;
    _settingsService->set("wifi", _settings);
    Logger::i("Wifi", "Settings updated, rectifying...");
}

void WifiService::platformInit() {
#ifndef NATIVE
    WiFiClass::mode(WIFI_STA);
#endif
}

void WifiService::disconnectSta() {
    Logger::i("Wifi", "STA SSID cleared or changed, disconnecting");
#ifndef NATIVE
    WiFi.disconnect(true);
#endif
    _staState = StaState::DISCONNECTED;
}

bool WifiService::platformHandleAPStart() {
#ifndef NATIVE
    if (WiFiClass::getMode() == WIFI_STA) {
        return WiFiClass::mode(WIFI_AP_STA);
    } else {
        return WiFiClass::mode(WIFI_AP);
    }
#else
    return WiFi.mode(WIFI_AP);
#endif
}

void WifiService::platformHandleAPStop() {
#ifndef NATIVE
    WiFiClass::mode(WIFI_STA);
#else
    WiFi.mode(WIFI_STA);
#endif
}

void WifiService::platformHandleSTAConnect() {
#ifndef NATIVE
    if (WiFiClass::getMode() == WIFI_AP) {
        WiFiClass::mode(WIFI_AP_STA);
    } else {
        WiFiClass::mode(WIFI_STA);
    }
#else
    WiFi.mode(WIFI_STA);
#endif
}


#ifdef NATIVE
void WifiService::mockWifiConnect() {
    WiFiClass::_status = WL_CONNECTED;
    WiFiClass::_ssid = WiFiClass::_targetSsid;
}

void WifiService::mockWifiDisconnect() {
    WiFiClass::_status = WL_DISCONNECTED;
    WiFiClass::_ssid = "";
}

void WifiService::mockWifiReset() {
    WiFiClass::_status = WL_DISCONNECTED;
    WiFiClass::_mode = WIFI_OFF;
    WiFiClass::_ssid = "";
    WiFiClass::_targetSsid = "";
    WiFiClass::_apSsid = "";
}
#endif
