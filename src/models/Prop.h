#ifndef PROP_H
#define PROP_H

#include <string>
#include <vector>
#include <ArduinoJson.h>

enum class LedType {
    WS2811
};

struct Prop {
    std::string id;
    LedType type = LedType::WS2811;
    std::string colorOrder = "RGB";
    uint32_t pixelCount = 0;
    uint8_t channelsPerPixel = 3;
    uint32_t offset = 0;   // in pixels
    uint32_t trailing = 0; // in pixels
    uint8_t brightness = 255; // 0-255

    uint32_t getTotalChannels() const {
        return (offset + pixelCount + trailing) * channelsPerPixel;
    }
};

namespace ArduinoJson {
    inline void convertToJson(const Prop& src, JsonVariant dst) {
        dst["id"] = src.id;
        dst["type"] = static_cast<int>(src.type);
        dst["colorOrder"] = src.colorOrder;
        dst["pixelCount"] = src.pixelCount;
        dst["channelsPerPixel"] = src.channelsPerPixel;
        dst["offset"] = src.offset;
        dst["trailing"] = src.trailing;
        dst["brightness"] = src.brightness;
    }

    inline void convertFromJson(JsonVariantConst src, Prop& dst) {
        dst.id = src["id"] | "";
        dst.type = static_cast<LedType>(src["type"] | static_cast<int>(LedType::WS2811));
        dst.colorOrder = src["colorOrder"] | "RGB";
        dst.pixelCount = src["pixelCount"] | 0;
        dst.channelsPerPixel = src["channelsPerPixel"] | 3;
        dst.offset = src["offset"] | 0;
        dst.trailing = src["trailing"] | 0;
        dst.brightness = src["brightness"] | 255;
    }

    inline bool canConvertFromJson(JsonVariantConst src, const Prop&) {
        return src["id"].is<std::string>();
    }

    inline void convertToJson(const std::vector<Prop>& src, JsonVariant dst) {
        JsonArray array = dst.to<JsonArray>();
        for (const auto& item : src) {
            array.add(item);
        }
    }

    inline void convertFromJson(JsonVariantConst src, std::vector<Prop>& dst) {
        dst.clear();
        JsonArrayConst array = src;
        for (JsonVariantConst item : array) {
            dst.push_back(item.as<Prop>());
        }
    }

    inline bool canConvertFromJson(JsonVariantConst src, const std::vector<Prop>&) {
        return src.is<JsonArrayConst>();
    }
}

#endif // PROP_H
