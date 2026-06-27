#include <unity.h>
#include "../../src/services/LedService.h"
#include "../../src/services/SettingsService.h"
#include "../../src/services/ApiService.h"
#include "../../src/core/ServiceManager.h"
#include <memory>
#include <vector>

void setUp(void) {
    remove("test_led.json");
    ServiceManager::getInstance().reset();
}

void tearDown(void) {
    remove("test_led.json");
}

void test_led_service_init() {
    auto settings = std::make_shared<SettingsService>("/test_led.json");
    settings->begin();
    
    Prop prop;
    prop.id = "p1";
    prop.pixelCount = 10;
    std::vector<Prop> props = {prop};
    settings->set("props", props);
    
    Port port;
    port.pin = 16;
    port.propIds = {"p1"};
    std::vector<Port> ports = {port};
    settings->set("ports", ports);
    
    LedService ledService(settings);
    TEST_ASSERT_TRUE(ledService.begin());
    
    TEST_ASSERT_EQUAL(1, ledService.getProps().size());
    TEST_ASSERT_EQUAL(1, ledService.getPorts().size());
    TEST_ASSERT_EQUAL_STRING("p1", ledService.getProps()[0].id.c_str());
}

void test_led_service_render() {
    auto settings = std::make_shared<SettingsService>("/test_led.json");
    settings->begin();
    
    Prop prop;
    prop.id = "p1";
    prop.pixelCount = 10;
    std::vector<Prop> props = {prop};
    
    Port port;
    port.pin = 16;
    port.propIds = {"p1"};
    std::vector<Port> ports = {port};
    
    LedService ledService(settings);
    ledService.setProps(props);
    ledService.setPorts(ports);
    ledService.begin();
    
    // In native, buses are MockBuses. 
    // We can't easily inspect MockBus internals from LedService unless we expose them or use a friend class.
    // But we can at least call loop() and ensure it doesn't crash.
    ledService.loop();
    
    TEST_ASSERT_EQUAL(1, ledService.getProps().size());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_led_service_init);
    RUN_TEST(test_led_service_render);
    return UNITY_END();
}
