#include <unity.h>
#include "../../src/models/Prop.h"
#include "../../src/models/Port.h"
#include "../../src/services/SettingsService.h"
#include <cstdio>
#include <vector>

void setUp(void) {
    remove("test_props_ports.json");
}

void tearDown(void) {
    remove("test_props_ports.json");
}

void test_prop_serialization() {
    Prop prop;
    prop.id = "test_prop";
    prop.type = LedType::WS2811;
    prop.colorOrder = "GRB";
    prop.pixelCount = 100;
    prop.channelsPerPixel = 3;
    prop.offset = 1;
    prop.trailing = 2;
    prop.brightness = 128;

    TEST_ASSERT_EQUAL(309, prop.getTotalChannels()); // (1 + 100 + 2) * 3 = 309

    SettingsService settings("/test_props_ports.json");
    settings.begin();

    std::vector<Prop> props;
    props.push_back(prop);

    TEST_ASSERT_TRUE(settings.set("props", props));

    SettingsService settings2("/test_props_ports.json");
    TEST_ASSERT_TRUE(settings2.begin());

    std::vector<Prop> loadedProps = settings2.get<std::vector<Prop>>("props");
    TEST_ASSERT_EQUAL(1, loadedProps.size());
    TEST_ASSERT_EQUAL_STRING("test_prop", loadedProps[0].id.c_str());
    TEST_ASSERT_EQUAL(100, loadedProps[0].pixelCount);
    TEST_ASSERT_EQUAL(3, loadedProps[0].channelsPerPixel);
    TEST_ASSERT_EQUAL(1, loadedProps[0].offset);
    TEST_ASSERT_EQUAL(2, loadedProps[0].trailing);
    TEST_ASSERT_EQUAL(128, loadedProps[0].brightness);
    TEST_ASSERT_EQUAL_STRING("GRB", loadedProps[0].colorOrder.c_str());
}

void test_port_serialization() {
    Port port;
    port.pin = 16;
    port.name = "Test Port";
    port.propIds.push_back("prop1");
    port.propIds.push_back("prop2");

    SettingsService settings("/test_props_ports.json");
    settings.begin();

    std::vector<Port> ports;
    ports.push_back(port);

    TEST_ASSERT_TRUE(settings.set("ports", ports));

    SettingsService settings2("/test_props_ports.json");
    TEST_ASSERT_TRUE(settings2.begin());

    std::vector<Port> loadedPorts = settings2.get<std::vector<Port>>("ports");
    TEST_ASSERT_EQUAL(1, loadedPorts.size());
    TEST_ASSERT_EQUAL(16, loadedPorts[0].pin);
    TEST_ASSERT_EQUAL_STRING("Test Port", loadedPorts[0].name.c_str());
    TEST_ASSERT_EQUAL(2, loadedPorts[0].propIds.size());
    TEST_ASSERT_EQUAL_STRING("prop1", loadedPorts[0].propIds[0].c_str());
    TEST_ASSERT_EQUAL_STRING("prop2", loadedPorts[0].propIds[1].c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_prop_serialization);
    RUN_TEST(test_port_serialization);
    return UNITY_END();
}
