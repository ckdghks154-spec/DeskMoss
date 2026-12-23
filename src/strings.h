#pragma once
// 화면 글자 (기획안 6장). 화면 안에는 숫자와 아이콘만 쓰고, 품목 이름은 툴팁에만 쓴다.
// 한국어는 raylib 기본 글꼴이 못 그리므로 툴팁만 Windows 의 Malgun Gothic 을 필요한 글자만 불러 그린다.
namespace str {
constexpr int kItemCount = 10; // 0 넓히기, 1 입양, 2~9 장식 8종 (기획안 5.3 순서)
inline const char* const ITEM_KO[kItemCount] = {
    "정원 넓히기", "모스링 입양", "버섯", "조약돌", "작은 등불", "물웅덩이", "고사리", "나무 의자", "풍차", "유리 온실",
};
inline const char* const ITEM_EN[kItemCount] = {
    "Expand garden", "Adopt a mossling", "Mushroom", "Pebble", "Little lantern", "Puddle",
    "Fern", "Wooden bench", "Windmill", "Glass greenhouse",
};
// 툴팁 둘째 부분: 효과 (장식은 정원에 놓여 있을 때만 — garden_perks())
inline const char* const DESC_KO[kItemCount] = {
    "이끼 +16px", "일반 80% · 희귀 16% · 전설 4%", "클릭하면 이슬 +1 (5분마다)", "이슬 클릭 대기 1초",
    "밤에 켜 두면 기본 이슬 +25%", "자리 비운 동안 이슬이 고임", "하루 입력 이슬 900까지 빠르게",
    "모스링 보너스 +9%", "기본 이슬 75초마다", "넓히기·입양 10% 할인",
};
inline const char* const DESC_EN[kItemCount] = {
    "Moss +16px", "Common 80% · Rare 16% · Legend 4%", "Click: +1 dew (every 5 min)", "Dew click cooldown 1s",
    "Lit at night: base dew +25%", "Collects dew while you're away", "Daily input dew cap 900",
    "Mossling bonus +9%", "Base dew every 75s", "Expand & adopt 10% off",
};
// 12마리를 채우면 입양 칸이 씨앗 주머니로 바뀐다 (gacha.h)
inline const char* seed_name(bool ko) { return ko ? "씨앗 주머니" : "Seed pouch"; }
inline const char* seed_desc(bool ko) {
    return ko ? "중복은 별, 더 드문 종류는 정원에" : "Dupes add stars, rarer ones join";
}
inline const char* shop_hint(bool ko) { return ko ? "마우스를 올리면 설명 · 꾹 누르면 계속 사요" : "Hover for details · hold to keep buying"; }
inline const char* tier(int t, bool ko) { // gacha::Tier 순서
    static const char* const kTier[2][4] = {{"Common", "Rare", "Legend", "Hidden"}, {"일반", "희귀", "전설", "히든"}};
    return (t < 0 || t > 3) ? "" : kTier[ko ? 1 : 0][t];
}
inline const char* draw_glyphs(bool ko) { return ko ? "0123456789 +번이슬별개새로만남!" : "0123456789 +pullsdewstarsNew!"; }
inline const char* desc(int i, bool ko) { return (i < 0 || i >= kItemCount) ? "" : (ko ? DESC_KO[i] : DESC_EN[i]); }
inline const char* item(int i, bool ko) { return (i < 0 || i >= kItemCount) ? "" : (ko ? ITEM_KO[i] : ITEM_EN[i]); }
} // namespace str
