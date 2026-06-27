#include <unity.h>
#include "../../src/services/SettingsService.h"
#include <cstdio>
#include <string>

void setUp(void) {
    // remove settings.json if it exists
    remove("settings.json");
}

void tearDown(void) {
    remove("settings.json");
}

void test_save_load_basic_types() {
    SettingsService settings("/settings.json");
    TEST_ASSERT_TRUE(settings.begin());

    settings.set("int_val", 42);
    settings.set("string_val", std::string("hello"));
    settings.set("bool_val", true);

    SettingsService settings2("/settings.json");
    TEST_ASSERT_TRUE(settings2.begin());

    TEST_ASSERT_EQUAL(42, settings2.get<int>("int_val"));
    TEST_ASSERT_EQUAL_STRING("hello", settings2.get<std::string>("string_val").c_str());
    TEST_ASSERT_TRUE(settings2.get<bool>("bool_val"));
}

struct MyConfig {
    int id;
    std::string name;
};

// ArduinoJson 7 converters for MyConfig
// These must be in the same namespace as the struct or in the ArduinoJson namespace
void convertToJson(const MyConfig& src, JsonVariant dst) {
    dst["id"] = src.id;
    dst["name"] = src.name;
}
void convertFromJson(JsonVariantConst src, MyConfig& dst) {
    dst.id = src["id"] | 0;
    dst.name = src["name"] | "";
}

bool canConvertFromJson(JsonVariantConst src, const MyConfig&) {
    return src["id"].is<int>() && src["name"].is<std::string>();
}

void test_save_load_struct() {
    SettingsService settings("/settings.json");
    settings.begin();

    MyConfig config = {1, "test"};
    settings.set("config", config);

    SettingsService settings2("/settings.json");
    settings2.begin();

    MyConfig loaded = settings2.get<MyConfig>("config");
    TEST_ASSERT_EQUAL(1, loaded.id);
    TEST_ASSERT_EQUAL_STRING("test", loaded.name.c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_save_load_basic_types);
    RUN_TEST(test_save_load_struct);
    return UNITY_END();
}
