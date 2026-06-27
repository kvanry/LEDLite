#include <unity.h>

#include "../../../../.platformio/packages/framework-arduinoespressif32/tools/sdk/esp32/include/unity/unity/src/unity.h"
#include "../../src/services/WifiService.h"
#include "../../src/services/SettingsService.h"
#include "../../src/core/ServiceManager.h"

void setUp(void) {
    remove("wifi_service_lifecycle.json");
    ServiceManager::getInstance().reset();
    WifiService::mockWifiReset();
}

void tearDown(void) {
    remove("wifi_service_lifecycle.json");
    ServiceManager::getInstance().reset();
}

void test_wifi_complete_lifecycle() {
    auto settings = std::make_shared<SettingsService>("/wifi_service_lifecycle.json");
    auto wifi = std::make_shared<WifiService>(settings);

    ServiceManager::getInstance().addService(settings);
    ServiceManager::getInstance().addService(wifi);

    wifi->loop();
    // 1. Initial state (AP only because staSsid is empty)
    TEST_ASSERT_TRUE_MESSAGE(ServiceManager::getInstance().beginAll(), "ServiceManager beginAll should succeed");
    TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(WifiState::AP_ONLY), static_cast<int>(wifi->getState()),
                              "Initial state should be AP_ONLY when staSsid is empty");

    // 2. Start connecting to STA
    WifiSettings s = wifi->getSettings();
    s.staSsid = "TargetWiFi";
    wifi->setSettings(s);
    TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(WifiState::AP_STA_CONNECTING), static_cast<int>(wifi->getState()),
                              "State should be AP_STA_CONNECTING after setting staSsid");

    // 3. Loop multiple times. Should NOT loop between connecting/disconnecting.
    // In our mock, SSID() returns "" while connecting (WL_IDLE_STATUS).
    for (int i = 0; i < 5; i++) {
        wifi->loop();
        TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(WifiState::AP_STA_CONNECTING), static_cast<int>(wifi->getState()),
                                  "State should remain AP_STA_CONNECTING during loop iterations");
    }

    // 4. Connect
    WifiService::mockWifiConnect();
    wifi->loop(); // updateWiFiStatus will see the change
    TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(WifiState::STA_CONNECTED), static_cast<int>(wifi->getState()),
                              "State should be STA_CONNECTED after successful connection");
    TEST_ASSERT_FALSE_MESSAGE(wifi->isApActive(), "AP should not be active when STA is connected");

    // 5. Change SSID
    s.staSsid = "NewWiFi";
    wifi->setSettings(s);
    // Should be back to connecting to new one.
    TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(WifiState::STA_CONNECTING), static_cast<int>(wifi->getState()),
                              "State should be STA_CONNECTING after changing SSID");

    // 6. Loop and verify no loop
    for (int i = 0; i < 5; i++) {
        wifi->loop();
        TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(WifiState::STA_CONNECTING), static_cast<int>(wifi->getState()),
                                  "State should remain STA_CONNECTING during loop iterations after SSID change");
    }

    // 7. Clear SSID and disable AP
    s.staSsid = "";
    s.apBehavior = ApBehavior::NEVER_OPEN;
    wifi->setSettings(s);
    // Should transition through DISCONNECTING to OFF
    TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(WifiState::DISCONNECTING), static_cast<int>(wifi->getState()),
                              "State should be DISCONNECTING after clearing SSID and disabling AP");

    WifiService::mockWifiDisconnect();
    wifi->loop();
    TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(WifiState::OFF), static_cast<int>(wifi->getState()),
                              "State should be OFF after disconnect completes");
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_wifi_complete_lifecycle);
    return UNITY_END();
}
