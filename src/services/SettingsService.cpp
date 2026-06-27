#include "SettingsService.h"
#include "../core/Logger.h"

#ifndef NATIVE
#include <LittleFS.h>
#else
#include <fstream>
#include <sstream>
#endif

SettingsService::SettingsService(const char* filename) : _filename(filename) {}

bool SettingsService::begin() {
    Logger::i("Settings", "Initializing Settings Service");
    platformInitFileSystem();
    return load();
}

bool SettingsService::load() {
    Logger::d("Settings", "Loading settings from %s", _filename.c_str());
    return platformLoad(doc, _filename);
}

bool SettingsService::save() {
    Logger::i("Settings", "Saving settings to %s", _filename.c_str());
    return platformSave(doc, _filename);
}

void SettingsService::clear() {
    doc.clear();
    save();
}

void SettingsService::platformInitFileSystem() {
#ifndef NATIVE
    if (!LittleFS.begin(true)) {
        Logger::e("Settings", "Failed to initialize LittleFS");
    }
#endif
}

bool SettingsService::platformLoad(JsonDocument& doc, const std::string& filename) {
#ifndef NATIVE
    if (!LittleFS.exists(filename.c_str())) {
        doc.clear();
        return true; 
    }
    File file = LittleFS.open(filename.c_str(), "r");
    if (!file) return false;
    DeserializationError error = deserializeJson(doc, file);
    file.close();
    return !error;
#else
    // For native, we strip the leading slash
    std::string nativePath = filename;
    if (!nativePath.empty() && nativePath[0] == '/') {
        nativePath = nativePath.substr(1);
    }
    
    std::ifstream file(nativePath);
    if (!file.is_open()) {
        doc.clear();
        return true;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    DeserializationError error = deserializeJson(doc, buffer.str());
    return !error;
#endif
}

bool SettingsService::platformSave(const JsonDocument& doc, const std::string& filename) {
#ifndef NATIVE
    File file = LittleFS.open(filename.c_str(), "w");
    if (!file) return false;
    serializeJson(doc, file);
    file.close();
    return true;
#else
    std::string nativePath = filename;
    if (!nativePath.empty() && nativePath[0] == '/') {
        nativePath = nativePath.substr(1);
    }
    
    std::ofstream file(nativePath);
    if (!file.is_open()) return false;
    
    serializeJson(doc, file);
    file.close();
    return true;
#endif
}
