#ifndef WIFI_SETTINGS_H
#define WIFI_SETTINGS_H

#include <string>
#include <ArduinoJson.h>

enum class WifiAuthType {
    AUTH_OPEN = 0,
    AUTH_WEP = 1,
    AUTH_WPA_PSK = 2,
    AUTH_WPA2_PSK = 3,
    AUTH_WPA_WPA2_PSK = 4,
    AUTH_WPA2_WPA3_PSK = 6
};

enum class ApBehavior {
    NEVER_OPEN = 0,
    HIDDEN = 1,
    OPEN_ON_FAILURE = 2
};

struct WifiSettings {
    std::string apSsid = "CLEDESP_AP";
    std::string apPassword = "";
    bool hideAp = false;
    
    std::string staSsid = "";
    std::string staPassword = "";
    WifiAuthType staAuthType = WifiAuthType::AUTH_WPA2_PSK;
    
    ApBehavior apBehavior = ApBehavior::OPEN_ON_FAILURE;
};

namespace ArduinoJson {
    inline void convertToJson(const WifiSettings& src, JsonVariant dst) {
        dst["apSsid"] = src.apSsid;
        dst["apPassword"] = src.apPassword;
        dst["hideAp"] = src.hideAp;
        dst["staSsid"] = src.staSsid;
        dst["staPassword"] = src.staPassword;
        dst["staAuthType"] = static_cast<int>(src.staAuthType);
        dst["apBehavior"] = static_cast<int>(src.apBehavior);
    }

    inline void convertFromJson(JsonVariantConst src, WifiSettings& dst) {
        dst.apSsid = src["apSsid"] | "CLEDESP_AP";
        dst.apPassword = src["apPassword"] | "";
        dst.hideAp = src["hideAp"] | false;
        dst.staSsid = src["staSsid"] | "";
        dst.staPassword = src["staPassword"] | "";
        dst.staAuthType = static_cast<WifiAuthType>(src["staAuthType"] | static_cast<int>(WifiAuthType::AUTH_WPA2_PSK));
        dst.apBehavior = static_cast<ApBehavior>(src["apBehavior"] | static_cast<int>(ApBehavior::OPEN_ON_FAILURE));
    }

    inline bool canConvertFromJson(JsonVariantConst src, const WifiSettings&) {
        return !src.isNull();
    }
}

#endif
