#pragma once
// 꾸미기 키트 (2026-12-22 결정: 색 테마 + 모스링 꾸미기). 순수 로직 — tests/test_kit.cpp 가 검사한다.
// 고르는 곳은 우클릭 메뉴 '꾸미기' (window_win32.cpp), 그리기는 art::set_theme · art::draw_accessory.
// 해금은 누적 이슬(econ::State::totalDew). 저장은 save.h (MossState).
#include <cstdint>

constexpr int kThemeCount = 4; // 0 초록(기본) · 1 가을 단풍 · 2 벚꽃 · 3 겨울 눈
inline constexpr int64_t kThemeUnlock[kThemeCount] = {0, 1500, 4000, 8000};

// 머리에는 종류별 머리 장식이 있으므로(모스링 뽑기 기획) 액세서리는 목·몸통에만 단다
constexpr int kAccCount = 6;   // 0 목도리 · 1 나비넥타이 · 2 꽃목걸이 · 3 방울 · 4 별 배지 · 5 작은 가방
inline constexpr int64_t kAccUnlock[kAccCount] = {200, 600, 1200, 2500, 5000, 10000};
constexpr int kAccNone = -1;
constexpr int kAccMixed = kAccCount; // 골고루: 해금된 것을 모스링마다 돌아가며

struct Kit {
    int theme = 0;
    int accessory = kAccNone; // kAccNone · 0~5 · kAccMixed
};

inline bool kit_theme_unlocked(int t, int64_t totalDew) {
    return t >= 0 && t < kThemeCount && totalDew >= kThemeUnlock[t];
}
inline bool kit_acc_unlocked(int a, int64_t totalDew) {
    return a >= 0 && a < kAccCount && totalDew >= kAccUnlock[a];
}

// 모스링 i 번째가 쓸 액세서리, 없으면 kAccNone. 잠긴 것은 쓰지 않는다
inline int kit_acc_for(const Kit& k, int mosslingIndex, int64_t totalDew) {
    if (k.accessory == kAccMixed) {
        int unlocked = 0;
        while (unlocked < kAccCount && kit_acc_unlocked(unlocked, totalDew)) ++unlocked; // 해금은 순서대로
        return unlocked ? mosslingIndex % unlocked : kAccNone;
    }
    return kit_acc_unlocked(k.accessory, totalDew) ? k.accessory : kAccNone;
}
