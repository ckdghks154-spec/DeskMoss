#pragma once
// 꾸미기 키트: 색 테마 + 모스링 액세서리. 순수 로직 — tests/test_kit.cpp 가 검사한다.
// 2026-12 경제 개편: 누적 이슬로 저절로 열리던 것을 상점 '테마'·'액세서리' 탭에서 이슬로 사는 것으로 바꿨다
// (재화 쓸 곳을 늘리고 고르는 재미를 주려고). 옛 세이브는 예전 기준으로 이미 열린 것을 그대로 가진다 (kit_grant_legacy).
// 고르는 곳: 상점 탭(사기·쓰기) + 우클릭 메뉴 '꾸미기'(가진 것 중 고르기). 그리기는 art::set_theme · art::draw_accessory.
#include <cstdint>

// 0 초록(기본) · 1 가을 단풍 · 2 벚꽃 · 3 겨울 눈 · 4 여름 바다 · 5 노을 · 6 라벤더 · 7 황금 이끼
constexpr int kThemeCount = 8;
inline constexpr int64_t kThemePrice[kThemeCount] = {0, 600, 1500, 3000, 4500, 6500, 9000, 12000};

// 머리에는 종류별 머리 장식이 있으므로(모스링 뽑기 기획) 액세서리는 목·몸통에만 단다
// 0 목도리 · 1 나비넥타이 · 2 꽃목걸이 · 3 방울 · 4 별 배지 · 5 작은 가방 · 6 잎 망토 · 7 진주 목걸이 · 8 줄무늬 목도리 · 9 하트 배지
constexpr int kAccCount = 10;
inline constexpr int64_t kAccPrice[kAccCount] = {100, 250, 500, 900, 1500, 2400, 3500, 5000, 7000, 9500};
constexpr int kAccNone = -1;
constexpr int kAccMixed = kAccCount; // 골고루: 가진 것을 모스링마다 돌아가며

struct Kit {
    int theme = 0;
    int accessory = kAccNone;  // kAccNone · 0~9 · kAccMixed
    uint32_t ownThemes = 1u;   // 가진 테마 비트 (0번은 처음부터)
    uint32_t ownAccs = 0;      // 가진 액세서리 비트
    bool sparkleOwned = false; // 반짝이는 정원 (별가루로 산다, stardust.h)
    bool sparkle = false;      //   켜 둠
};

inline bool kit_theme_owned(const Kit& k, int t) { return t >= 0 && t < kThemeCount && (k.ownThemes >> t & 1u); }
inline bool kit_acc_owned(const Kit& k, int a) { return a >= 0 && a < kAccCount && (k.ownAccs >> a & 1u); }
inline int kit_acc_owned_count(const Kit& k) {
    int n = 0;
    for (int a = 0; a < kAccCount; ++a) n += kit_acc_owned(k, a);
    return n;
}

// 모스링 i 번째가 쓸 액세서리, 없으면 kAccNone. 안 가진 것은 쓰지 않는다
inline int kit_acc_for(const Kit& k, int mosslingIndex) {
    if (k.accessory == kAccMixed) {
        const int n = kit_acc_owned_count(k);
        if (n == 0) return kAccNone;
        int want = mosslingIndex % n;
        for (int a = 0; a < kAccCount; ++a)
            if (kit_acc_owned(k, a) && want-- == 0) return a;
        return kAccNone;
    }
    return kit_acc_owned(k, k.accessory) ? k.accessory : kAccNone;
}

enum class KitBuy : uint8_t { Ok, NoDew, Owned, BadKind };
// 산다(이슬을 뺀다). 사면 바로 쓴다 — 산 걸 바로 보여 줘야 산 맛이 난다
inline KitBuy kit_buy_theme(Kit& k, int64_t& dew, int t) {
    if (t < 0 || t >= kThemeCount) return KitBuy::BadKind;
    if (kit_theme_owned(k, t)) return KitBuy::Owned;
    if (dew < kThemePrice[t]) return KitBuy::NoDew;
    dew -= kThemePrice[t];
    k.ownThemes |= 1u << t;
    k.theme = t;
    return KitBuy::Ok;
}
inline KitBuy kit_buy_acc(Kit& k, int64_t& dew, int a) {
    if (a < 0 || a >= kAccCount) return KitBuy::BadKind;
    if (kit_acc_owned(k, a)) return KitBuy::Owned;
    if (dew < kAccPrice[a]) return KitBuy::NoDew;
    dew -= kAccPrice[a];
    k.ownAccs |= 1u << a;
    k.accessory = a;
    return KitBuy::Ok;
}

// 옛 세이브(누적 이슬 해금 시절): 그때 기준으로 열려 있던 것은 가진 것으로 넘긴다
inline void kit_grant_legacy(Kit& k, int64_t totalDew) {
    static constexpr int64_t kOldTheme[4] = {0, 1500, 4000, 8000};
    static constexpr int64_t kOldAcc[6] = {200, 600, 1200, 2500, 5000, 10000};
    for (int t = 0; t < 4; ++t)
        if (totalDew >= kOldTheme[t]) k.ownThemes |= 1u << t;
    for (int a = 0; a < 6; ++a)
        if (totalDew >= kOldAcc[a]) k.ownAccs |= 1u << a;
}
