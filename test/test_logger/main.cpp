#include <unity.h>
#include "../../src/core/Logger.h"

void test_logger_level_management() {
    Logger::setLevel(LogLevel::WARN);
    TEST_ASSERT_EQUAL(LogLevel::WARN, Logger::getLevel());
    
    Logger::setLevel(LogLevel::DEBUG);
    TEST_ASSERT_EQUAL(LogLevel::DEBUG, Logger::getLevel());
}

void test_logger_toggle() {
    Logger::setEnabled(false);
    TEST_ASSERT_FALSE(Logger::isEnabled());
    
    Logger::setEnabled(true);
    TEST_ASSERT_TRUE(Logger::isEnabled());
}

void test_logger_printing() {
    // This just ensures it doesn't crash and we can see output in test logs
    Logger::setLevel(LogLevel::VERBOSE);
    Logger::v("Test", "Verbose message: %d", 1);
    Logger::d("Test", "Debug message: %d", 2);
    Logger::i("Test", "Info message: %d", 3);
    Logger::w("Test", "Warn message: %d", 4);
    Logger::e("Test", "Error message: %d", 5);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_logger_level_management);
    RUN_TEST(test_logger_toggle);
    RUN_TEST(test_logger_printing);
    return UNITY_END();
}
