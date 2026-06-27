#include "Logger.h"

#ifndef NATIVE
#include <Arduino.h>
#else
#include <cstdio>
#endif

LogLevel Logger::_level = LogLevel::INFO;

#ifdef DISABLE_LOGGING
bool Logger::_enabled = false;
#else
bool Logger::_enabled = true;
#endif

void Logger::setLevel(LogLevel level) {
    _level = level;
}

void Logger::setEnabled(bool enabled) {
    _enabled = enabled;
}

void Logger::v(const char* tag, const char* format, ...) {
    va_list args;
    va_start(args, format);
    log(LogLevel::VERBOSE, tag, format, args);
    va_end(args);
}

void Logger::d(const char* tag, const char* format, ...) {
    va_list args;
    va_start(args, format);
    log(LogLevel::DEBUG, tag, format, args);
    va_end(args);
}

void Logger::i(const char* tag, const char* format, ...) {
    va_list args;
    va_start(args, format);
    log(LogLevel::INFO, tag, format, args);
    va_end(args);
}

void Logger::w(const char* tag, const char* format, ...) {
    va_list args;
    va_start(args, format);
    log(LogLevel::WARN, tag, format, args);
    va_end(args);
}

void Logger::e(const char* tag, const char* format, ...) {
    va_list args;
    va_start(args, format);
    log(LogLevel::ERROR, tag, format, args);
    va_end(args);
}

void Logger::log(LogLevel level, const char* tag, const char* format, va_list args) {
    if (!_enabled || level < _level) return;
    platformWrite(level, tag, format, args);
}

void Logger::platformWrite(LogLevel level, const char* tag, const char* format, va_list args) {
#ifndef NATIVE
    Serial.printf("[%s] [%s] ", levelToString(level), tag);
    char buffer[256];
    vsnprintf(buffer, sizeof(buffer), format, args);
    Serial.println(buffer);
#else
    printf("[%s] [%s] ", levelToString(level), tag);
    vprintf(format, args);
    printf("\n");
#endif
}

const char* Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::VERBOSE: return "V";
        case LogLevel::DEBUG:   return "D";
        case LogLevel::INFO:    return "I";
        case LogLevel::WARN:    return "W";
        case LogLevel::ERROR:   return "E";
        default:                return "?";
    }
}
