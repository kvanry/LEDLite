#include <unity.h>
#include "../src/services/ApiService.h"
#include "../src/services/WifiService.h"
#include "../src/services/SettingsService.h"
#include "../src/core/ServiceManager.h"
#include "../src/controllers/WifiController.h"
#include <memory>
#include <cstdio>

void setUp(void) {
    remove("api_test_settings.json");
    remove("api_test_settings_partial.json");
    ServiceManager::getInstance().reset();
}

void tearDown(void) {
    remove("api_test_settings.json");
    remove("api_test_settings_partial.json");
    ServiceManager::getInstance().reset();
}

void test_api_wifi_endpoints() {
    auto settings = std::make_shared<SettingsService>("/api_test_settings.json");
    auto api = std::make_shared<ApiService>();
    auto wifi = std::make_shared<WifiService>(settings);
    
    ServiceManager::getInstance().addService(settings);
    ServiceManager::getInstance().addService(api);
    ServiceManager::getInstance().addService(wifi);
    
    TEST_ASSERT_TRUE(ServiceManager::getInstance().beginAll());
    
    const auto& routes = api->getRoutes();
    TEST_ASSERT_EQUAL(3, routes.size());
    
    // Test root route exists
    bool foundRoot = false;
    for (const auto& r : routes) {
        if (r.path == "/" && r.method == HTTP_GET) {
            foundRoot = true;
        }
    }
    TEST_ASSERT_TRUE(foundRoot);

    // Test GET /api/wifi
    bool foundGet = false;
    for (const auto& r : routes) {
        if (r.path == "/api/wifi" && r.method == HTTP_GET) {
            foundGet = true;
            r.handler();
            
            JsonDocument doc;
            deserializeJson(doc, api->getLastJsonResponse());
            TEST_ASSERT_EQUAL_STRING("CLEDESP_AP", doc["apSsid"].as<const char*>());
        }
    }
    TEST_ASSERT_TRUE(foundGet);
    
    // Test POST /api/wifi
    bool foundPost = false;
    for (const auto& r : routes) {
        if (r.path == "/api/wifi" && r.method == HTTP_POST) {
            foundPost = true;
            
            JsonDocument updateDoc;
            updateDoc["apSsid"] = "NewSSID";
            updateDoc["apPassword"] = "newpass";
            std::string body;
            serializeJson(updateDoc, body);
            
            api->setMockRequestBody(body);
            r.handler();
            
            JsonDocument responseDoc;
            deserializeJson(responseDoc, api->getLastJsonResponse());
            TEST_ASSERT_EQUAL_STRING("success", responseDoc["status"].as<const char*>());
            
            // Verify settings were updated in WifiService
            TEST_ASSERT_EQUAL_STRING("NewSSID", wifi->getSettings().apSsid.c_str());
        }
    }
    TEST_ASSERT_TRUE(foundPost);
}

void test_api_wifi_partial_update() {
    auto settings = std::make_shared<SettingsService>("/api_test_settings_partial.json");
    auto api = std::make_shared<ApiService>();
    auto wifi = std::make_shared<WifiService>(settings);
    
    ServiceManager::getInstance().addService(settings);
    ServiceManager::getInstance().addService(api);
    ServiceManager::getInstance().addService(wifi);
    
    // Set a dummy SSID so AP doesn't open immediately
    WifiSettings initial;
    initial.staSsid = "some-ssid";
    settings->set("wifi", initial);

    TEST_ASSERT_TRUE(ServiceManager::getInstance().beginAll());
    
    const auto& routes = api->getRoutes();
    
    // Initial state: AP should be inactive because we have a STA SSID and default is OPEN_ON_FAILURE
    TEST_ASSERT_FALSE(wifi->isApActive());
    TEST_ASSERT_EQUAL(static_cast<int>(WifiState::STA_CONNECTING), static_cast<int>(wifi->getState()));
    
    // Post update for only apBehavior
    bool foundPost = false;
    for (const auto& r : routes) {
        if (r.path == "/api/wifi" && r.method == HTTP_POST) {
            foundPost = true;
            JsonDocument updateDoc;
            updateDoc["apBehavior"] = static_cast<int>(ApBehavior::HIDDEN);
            std::string body;
            serializeJson(updateDoc, body);
            
            api->setMockRequestBody(body);
            r.handler();
            
            // Verify AP is now active
            TEST_ASSERT_TRUE(wifi->isApActive());
            TEST_ASSERT_EQUAL(static_cast<int>(WifiState::AP_STA_CONNECTING), static_cast<int>(wifi->getState()));
            
            // Verify other settings remained default
            TEST_ASSERT_EQUAL_STRING("CLEDESP_AP", wifi->getSettings().apSsid.c_str());
        }
    }
    TEST_ASSERT_TRUE(foundPost);
}

void test_wifi_ap_immediate_open() {
    auto settings = std::make_shared<SettingsService>("/api_test_immediate.json");
    auto wifi = std::make_shared<WifiService>(settings);
    
    ServiceManager::getInstance().addService(settings);
    ServiceManager::getInstance().addService(wifi);
    
    // Initial state: staSsid is empty, apBehavior is OPEN_ON_FAILURE
    TEST_ASSERT_TRUE(ServiceManager::getInstance().beginAll());
    
    // Verify AP is active immediately
    TEST_ASSERT_TRUE(wifi->isApActive());
    TEST_ASSERT_EQUAL(static_cast<int>(WifiState::AP_ONLY), static_cast<int>(wifi->getState()));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_api_wifi_endpoints);
    RUN_TEST(test_api_wifi_partial_update);
    RUN_TEST(test_wifi_ap_immediate_open);
    return UNITY_END();
}
