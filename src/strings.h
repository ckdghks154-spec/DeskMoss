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
inline const char* item(int i, bool ko) { return (i < 0 || i >= kItemCount) ? "" : (ko ? ITEM_KO[i] : ITEM_EN[i]); }
} // namespace str
