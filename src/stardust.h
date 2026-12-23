#pragma once
// 별가루 — 뽑기 중복으로 모으는 두 번째 재화와 쓰는 곳 (2026-12 결정). 순수 로직: tests/test_stardust.cpp.
// 이슬은 PC 를 쓰면 모이고, 별가루는 모스링을 모으면(중복) 모인다 — 12마리를 채운 뒤에도 뽑기를 계속할 이유.
// 쓰는 곳 (상점 '별가루' 탭): 희귀 씨앗 · 전설 씨앗 · 별의 축복(모든 이슬 +3%/단계) · 행운(확정 보정 4→3→2) · 반짝이는 정원
#include <cstdint>

#include "econ.h"
#include "gacha.h"
#include "garden.h"
#include "kit.h"
#include "world.h"

namespace dust {
enum Item : int { kRareSeed, kLegendSeed, kBlessing, kLuck, kSparkle, kItems };
constexpr int kRareSeedPrice = 20, kLegendSeedPrice = 80, kSparklePrice = 40;
constexpr int kBlessMax = 10;
constexpr double kBlessPer = 0.03;
constexpr int kLuckMax = 2;
inline constexpr int64_t kLuckPrice[kLuckMax] = {50, 120};

inline int64_t bless_price(int level) {
    if (level < 0 || level >= kBlessMax) return -1;
    double p = 15;
    for (int i = 0; i < level; ++i) p *= 1.45;
    return static_cast<int64_t>(p + 1e-9);
}
// 품목 값, 다 샀거나 이미 가졌으면 -1
inline int64_t price(int item, const econ::State& s, const Kit& k) {
    switch (item) {
    case kRareSeed: return kRareSeedPrice;
    case kLegendSeed: return kLegendSeedPrice;
    case kBlessing: return bless_price(s.blessing);
    case kLuck: return (s.luck >= 0 && s.luck < kLuckMax) ? kLuckPrice[s.luck] : -1;
    case kSparkle: return k.sparkleOwned ? -1 : kSparklePrice;
    default: return -1;
    }
}
inline int pity(const econ::State& s) { return gacha::kPity - (s.luck < 0 ? 0 : (s.luck > kLuckMax ? kLuckMax : s.luck)); }
inline double all_mult(const econ::State& s, const gacha::Collection& c) { return 1.0 + kBlessPer * s.blessing + gacha::dex_bonus(c); }

// 사기. 씨앗은 seeds[0] 희귀 · seeds[1] 전설 에 더해 두고 뽑기는 부르는 쪽(main)이 한다. 반짝이는 정원은 산 뒤 켜고 끈다
enum class Buy : uint8_t { Ok, NoDust, Maxed, Toggled, BadKind };
inline Buy buy(int item, econ::State& s, Kit& k, int (&seeds)[2]) {
    if (item == kSparkle && k.sparkleOwned) { k.sparkle = !k.sparkle; return Buy::Toggled; }
    if (item < 0 || item >= kItems) return Buy::BadKind;
    const int64_t p = price(item, s, k);
    if (p < 0) return Buy::Maxed;
    if (s.stardust < p) return Buy::NoDust;
    s.stardust -= p;
    switch (item) {
    case kRareSeed: ++seeds[0]; break;
    case kLegendSeed: ++seeds[1]; break;
    case kBlessing: ++s.blessing; break;
    case kLuck: ++s.luck; break;
    case kSparkle: k.sparkleOwned = k.sparkle = true; break;
    default: break;
    }
    return Buy::Ok;
}
} // namespace dust

// 지금 효과: 놓인 장식 + 성장 업그레이드 + 별의 축복·도감 보너스 + 정원에 나온 희귀·전설·히든
inline econ::Perks perks_now(const Garden& g, bool night, const econ::State& s, const gacha::Collection& c, const World* w = nullptr) {
    econ::Perks p = garden_perks(g, night, &s.upg);
    p.allMult = dust::all_mult(s, c);
    if (w) {
        int sp[econ::kMaxMosslings], n = 0;
        for (const Mossling& m : w->moss)
            if (n < econ::kMaxMosslings) sp[n++] = m.species;
        p.allMult += gacha::garden_bonus(sp, n);
    }
    return p;
}
