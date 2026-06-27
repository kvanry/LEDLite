#include <unity.h>
#include "../../src/models/WifiSettings.h"
#include "../../src/services/SettingsService.h"
#include <cstdio>

void setUp(void) {
    remove("wifi_test.json");
}

void tearDown(void) {
    remove("wifi_test.json");
}

void test_wifi_settings_serialization() {
    SettingsService settings("/wifi_test.json");
    settings.begin();

    WifiSettings wifi;
    wifi.apSsid = "MyAP";
    wifi.apPassword = "password123";
    wifi.hideAp = true;
    wifi.staSsid = "HomeWiFi";
    wifi.staPassword = "secretpassword";
    wifi.staAuthType = WifiAuthType::AUTH_WPA2_PSK;
    wifi.apBehavior = ApBehavior::NEVER_OPEN;

    TEST_ASSERT_TRUE(settings.set("wifi", wifi));

    SettingsService settings2("/wifi_test.json");
    TEST_ASSERT_TRUE(settings2.begin());

    WifiSettings loaded = settings2.get<WifiSettings>("wifi");

    TEST_ASSERT_EQUAL_STRING("MyAP", loaded.apSsid.c_str());
    TEST_ASSERT_EQUAL_STRING("password123", loaded.apPassword.c_str());
    TEST_ASSERT_TRUE(loaded.hideAp);
    TEST_ASSERT_EQUAL_STRING("HomeWiFi", loaded.staSsid.c_str());
    TEST_ASSERT_EQUAL_STRING("secretpassword", loaded.staPassword.c_str());
    TEST_ASSERT_EQUAL(static_cast<int>(WifiAuthType::AUTH_WPA2_PSK), static_cast<int>(loaded.staAuthType));
    TEST_ASSERT_EQUAL(static_cast<int>(ApBehavior::NEVER_OPEN), static_cast<int>(loaded.apBehavior));
}

void test_wifi_settings_defaults() {
    SettingsService settings("/wifi_test_empty.json");
    settings.begin();

    WifiSettings loaded = settings.get<WifiSettings>("wifi");

    TEST_ASSERT_EQUAL_STRING("CLEDESP_AP", loaded.apSsid.c_str());
    TEST_ASSERT_FALSE(loaded.hideAp);
    TEST_ASSERT_EQUAL(static_cast<int>(ApBehavior::OPEN_ON_FAILURE), static_cast<int>(loaded.apBehavior));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_wifi_settings_serialization);
    RUN_TEST(test_wifi_settings_defaults);
    return UNITY_END();
}
