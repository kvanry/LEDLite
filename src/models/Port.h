#ifndef PORT_H
#define PORT_H

#include <string>
#include <vector>
#include <ArduinoJson.h>

struct Port {
    uint8_t pin = 0;
    std::string name;
    std::vector<std::string> propIds;
};

namespace ArduinoJson {
    inline void convertToJson(const Port& src, JsonVariant dst) {
        dst["pin"] = src.pin;
        dst["name"] = src.name;
        JsonArray propsArray = dst["props"].to<JsonArray>();
        for (const auto& id : src.propIds) {
            propsArray.add(id);
        }
    }

    inline void convertFromJson(JsonVariantConst src, Port& dst) {
        dst.pin = src["pin"] | 0;
        dst.name = src["name"] | "";
        dst.propIds.clear();
        JsonArrayConst propsArray = src["props"];
        for (JsonVariantConst id : propsArray) {
            dst.propIds.push_back(id.as<std::string>());
        }
    }

    inline bool canConvertFromJson(JsonVariantConst src, const Port&) {
        return src["pin"].is<int>();
    }

    inline void convertToJson(const std::vector<Port>& src, JsonVariant dst) {
        JsonArray array = dst.to<JsonArray>();
        for (const auto& item : src) {
            array.add(item);
        }
    }

    inline void convertFromJson(JsonVariantConst src, std::vector<Port>& dst) {
        dst.clear();
        JsonArrayConst array = src;
        for (JsonVariantConst item : array) {
            dst.push_back(item.as<Port>());
        }
    }

    inline bool canConvertFromJson(JsonVariantConst src, const std::vector<Port>&) {
        return src.is<JsonArrayConst>();
    }
}

#endif // PORT_H
