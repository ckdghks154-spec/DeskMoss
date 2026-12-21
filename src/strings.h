#pragma once
#include <string>

namespace DeskMoss {

enum class Language {
    Korean,
    English
};

inline Language GetSystemLanguage() {
    // Default to Korean if locale contains ko, else English
    // Can check via Windows API or env, default to Korean for user convenience
    return Language::Korean;
}

inline const char* GetString(const char* key, Language lang = Language::Korean) {
    if (lang == Language::Korean) {
        if (string_equals(key, "shop_title")) return "이끼 정원 상점";
        if (string_equals(key, "garden_expand")) return "정원 넓히기";
        if (string_equals(key, "mossling_adopt")) return "모스링 입양";
        if (string_equals(key, "decor_mushroom")) return "버섯";
        if (string_equals(key, "decor_pebble")) return "조약돌";
        if (string_equals(key, "decor_lantern")) return "작은 등불";
        if (string_equals(key, "decor_puddle")) return "물웅덩이";
        if (string_equals(key, "decor_fern")) return "고사리";
        if (string_equals(key, "decor_chair")) return "나무 의자";
        if (string_equals(key, "decor_windmill")) return "풍차";
        if (string_equals(key, "decor_greenhouse")) return "유리 온실";
        if (string_equals(key, "scale")) return "크기 배율";
        if (string_equals(key, "topmost")) return "항상 위";
        if (string_equals(key, "sound")) return "소리 켜기";
        if (string_equals(key, "startup")) return "Windows 시작 시 실행";
        if (string_equals(key, "exit")) return "종료";
    } else {
        if (string_equals(key, "shop_title")) return "Moss Shop";
        if (string_equals(key, "garden_expand")) return "Expand Garden";
        if (string_equals(key, "mossling_adopt")) return "Adopt Mossling";
        if (string_equals(key, "decor_mushroom")) return "Mushroom";
        if (string_equals(key, "decor_pebble")) return "Pebble";
        if (string_equals(key, "decor_lantern")) return "Small Lantern";
        if (string_equals(key, "decor_puddle")) return "Puddle";
        if (string_equals(key, "decor_fern")) return "Fern";
        if (string_equals(key, "decor_chair")) return "Wooden Chair";
        if (string_equals(key, "decor_windmill")) return "Windmill";
        if (string_equals(key, "decor_greenhouse")) return "Greenhouse";
        if (string_equals(key, "scale")) return "Scale";
        if (string_equals(key, "topmost")) return "Topmost";
        if (string_equals(key, "sound")) return "Sound";
        if (string_equals(key, "startup")) return "Run at Startup";
        if (string_equals(key, "exit")) return "Exit";
    }
    return key;
}

private:
inline static bool string_equals(const char* a, const char* b) {
    return std::string(a) == std::string(b);
}

} // namespace DeskMoss
