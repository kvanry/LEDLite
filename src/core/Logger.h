#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <cstdarg>

#ifndef NATIVE
#include <Arduino.h>
#else
#include <cstdio>
#endif

enum class LogLevel {
    VERBOSE = 0,
    DEBUG = 1,
    INFO = 2,
    WARN = 3,
    ERROR = 4,
    NONE = 5
};

class Logger {
public:
    static void setLevel(LogLevel level);
    static void setEnabled(bool enabled);
    static bool isEnabled() { return _enabled; }
    static LogLevel getLevel() { return _level; }

    static void v(const char* tag, const char* format, ...);
    static void d(const char* tag, const char* format, ...);
    static void i(const char* tag, const char* format, ...);
    static void w(const char* tag, const char* format, ...);
    static void e(const char* tag, const char* format, ...);

private:
    static void log(LogLevel level, const char* tag, const char* format, va_list args);
    static void platformWrite(LogLevel level, const char* tag, const char* format, va_list args);
    static const char* levelToString(LogLevel level);
    
    static LogLevel _level;
    static bool _enabled;
};

#endif // LOGGER_H
