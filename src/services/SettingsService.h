#ifndef SETTINGS_SERVICE_H
#define SETTINGS_SERVICE_H

#include "Service.h"
#include <ArduinoJson.h>
#include <string>

class SettingsService : public Service {
public:
    explicit SettingsService(const char* filename = "/settings.json");
    
    bool begin() override;
    const char* getName() const override { return "SettingsService"; }

    /**
     * @brief Get a value by key.
     * @tparam T The type of the value.
     * @param key The key in the JSON object.
     * @param defaultValue The value to return if the key is not found.
     * @return The value associated with the key, or defaultValue if not found.
     */
    template<typename T>
    T get(const std::string& key, const T& defaultValue = T()) const {
        if (doc[key].is<T>()) {
            return doc[key].as<T>();
        }
        return defaultValue;
    }

    /**
     * @brief Set a value by key and save to file.
     * @tparam T The type of the value.
     * @param key The key in the JSON object.
     * @param value The value to set.
     * @return true if successfully saved, false otherwise.
     * 
     * @note To use custom structs, you must implement ArduinoJson converters:
     * @code
     * struct MyStruct { int a; };
     * void convertToJson(const MyStruct& src, JsonVariant dst) { dst["a"] = src.a; }
     * void convertFromJson(JsonVariantConst src, MyStruct& dst) { dst.a = src["a"] | 0; }
     * bool canConvertFromJson(JsonVariantConst src, const MyStruct&) { return src["a"].is<int>(); }
     * @endcode
     */
    template<typename T>
    bool set(const std::string& key, const T& value) {
        doc[key] = value;
        return save();
    }

    /**
     * @brief Save the current settings to the filesystem.
     * @return true if successful.
     */
    bool save();

    /**
     * @brief Load settings from the filesystem.
     * @return true if successful.
     */
    bool load();

    /**
     * @brief Clear all settings.
     */
    void clear();

private:
    void platformInitFileSystem();
    bool platformLoad(JsonDocument& doc, const std::string& filename);
    bool platformSave(const JsonDocument& doc, const std::string& filename);

    std::string _filename;
    JsonDocument doc;
};

#endif // SETTINGS_SERVICE_H
