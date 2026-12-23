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
    "밤에 켜 두면 기본 이슬 +25%", "자리 비운 동안 이슬이 고임", "하루 입력 이슬 상한 +100",
    "모스링 보너스 +1%p", "기본 이슬 15% 빨리", "넓히기·입양 10% 할인",
};
inline const char* const DESC_EN[kItemCount] = {
    "Moss +16px", "Common 80% · Rare 16% · Legend 4%", "Click: +3 dew (every 5 min)", "Dew click cooldown 1s",
    "Lit at night: base dew +25%", "Collects dew while you're away", "Daily input dew cap +100",
    "Mossling bonus +1%p", "Base dew 15% faster", "Expand & adopt 10% off",
};
// 12마리를 채우면 입양 칸이 씨앗 주머니로 바뀐다 (gacha.h)
inline const char* seed_name(bool ko) { return ko ? "씨앗 주머니" : "Seed pouch"; }
inline const char* seed_desc(bool ko) {
    return ko ? "중복은 별, 더 드문 종류는 정원에" : "Dupes add stars, rarer ones join";
}
// 상점 탭 (shop.h kTab*)
constexpr int kTabCount = 5;
inline const char* tab(int t, bool ko) {
    static const char* const k[2][kTabCount] = {{"Garden", "Growth", "Themes", "Outfits", "Stardust"},
                                               {"정원", "성장", "테마", "액세서리", "별가루"}};
    return (t < 0 || t >= kTabCount) ? "" : k[ko ? 1 : 0][t];
}
inline const char* tab_desc(int t, bool ko) {
    static const char* const k[2][kTabCount] = {
        {"Expand · adopt · decorations", "Upgrades that make more dew", "Garden colors — click one you own to use it",
         "Mossling outfits — click again to take off", "Duplicate mosslings turn into stardust — spend it here"},
        {"넓히기 · 입양 · 장식", "이슬이 더 잘 모이는 업그레이드", "정원 색 — 가진 것을 누르면 바꿔요", "모스링 옷 — 쓴 걸 다시 누르면 벗어요",
         "중복 모스링이 별가루가 돼요 — 여기서 써요"}};
    return (t < 0 || t >= kTabCount) ? "" : k[ko ? 1 : 0][t];
}
// 성장 업그레이드 (econ::Upg 순서)
inline const char* upg(int i, bool ko) {
    static const char* const k[2][5] = {{"Busy hands", "Gentle breeze", "Deep puddle", "Big dew bowl", "Kind neighbors"},
                                       {"부지런한 손", "산들바람", "깊은 웅덩이", "큰 이슬 그릇", "다정한 이웃"}};
    return (i < 0 || i >= 5) ? "" : k[ko ? 1 : 0][i];
}
inline const char* upg_desc(int i, bool ko) {
    static const char* const k[2][5] = {
        {"Typing dew +10% per level", "Base dew 6s sooner per level", "Puddle holds +10, fills faster", "Daily input cap +100",
         "Mossling bonus +1%p per level"},
        {"입력 이슬 단계마다 +10%", "기본 이슬 단계마다 6초 빨리", "웅덩이 +10방울 · 더 빨리 고임", "하루 입력 상한 +100",
         "모스링 보너스 단계마다 +1%p"}};
    return (i < 0 || i >= 5) ? "" : k[ko ? 1 : 0][i];
}
// 별가루 품목 (dust::Item 순서)
inline const char* dust_name(int i, bool ko) {
    static const char* const k[2][5] = {{"Rare seed", "Legend seed", "Star blessing", "Lucky charm", "Sparkling garden"},
                                       {"희귀 씨앗", "전설 씨앗", "별의 축복", "행운", "반짝이는 정원"}};
    return (i < 0 || i >= 5) ? "" : k[ko ? 1 : 0][i];
}
inline const char* dust_desc(int i, bool ko) {
    static const char* const k[2][5] = {
        {"Rare or better, guaranteed", "Legendary, guaranteed", "All dew +3% per level", "Guarantee comes 1 sooner",
         "Stars twinkle over the garden"},
        {"희귀 이상 확정", "전설 확정", "모든 이슬 단계마다 +3%", "확정 보정이 1번 빨라져요", "정원 위에 별이 반짝여요"}};
    return (i < 0 || i >= 5) ? "" : k[ko ? 1 : 0][i];
}
inline const char* theme_name(int t, bool ko) {
    static const char* const k[2][8] = {
        {"Green", "Autumn leaves", "Cherry blossom", "Winter snow", "Summer sea", "Sunset", "Lavender", "Golden moss"},
        {"초록", "가을 단풍", "벚꽃", "겨울 눈", "여름 바다", "노을", "라벤더", "황금 이끼"}};
    return (t < 0 || t >= 8) ? "" : k[ko ? 1 : 0][t];
}
inline const char* acc_name(int a, bool ko) {
    static const char* const k[2][10] = {
        {"Scarf", "Bow tie", "Flower garland", "Bell", "Star badge", "Little bag", "Leaf cape", "Pearl necklace", "Striped scarf",
         "Heart badge"},
        {"목도리", "나비넥타이", "꽃목걸이", "방울", "별 배지", "작은 가방", "잎 망토", "진주 목걸이", "줄무늬 목도리", "하트 배지"}};
    return (a < 0 || a >= 10) ? "" : k[ko ? 1 : 0][a];
}
// 상태 꼬리말: 쓰는 중 · 눌러서 쓰기 · 단계 n/최대
inline const char* in_use(bool ko) { return ko ? "쓰는 중" : "In use"; }
inline const char* tap_to_use(bool ko) { return ko ? "눌러서 쓰기" : "Click to use"; }
inline const char* buy_to_use(bool ko) { return ko ? "사면 바로 써요" : "Use it right after buying"; }
inline const char* level_fmt(bool ko) { return ko ? "단계 %d/%d" : "Lv %d/%d"; }
inline const char* dev_label() { return "DEV"; }
inline const char* shop_hint(bool ko) { return ko ? "왼쪽 탭으로 품목을 바꿔요 · 꾹 누르면 계속 사요" : "Switch tabs on the left · hold to keep buying"; }
inline const char* tier(int t, bool ko) { // gacha::Tier 순서
    static const char* const kTier[2][4] = {{"Common", "Rare", "Legend", "Hidden"}, {"일반", "희귀", "전설", "히든"}};
    return (t < 0 || t > 3) ? "" : kTier[ko ? 1 : 0][t];
}
inline const char* draw_glyphs(bool ko) { return ko ? "0123456789 +/%p번이슬별가루개새로만남!" : "0123456789 +/%pullsdewstarsNew!Lvu"; }
inline const char* desc(int i, bool ko) { return (i < 0 || i >= kItemCount) ? "" : (ko ? DESC_KO[i] : DESC_EN[i]); }
inline const char* item(int i, bool ko) { return (i < 0 || i >= kItemCount) ? "" : (ko ? ITEM_KO[i] : ITEM_EN[i]); }
} // namespace str
