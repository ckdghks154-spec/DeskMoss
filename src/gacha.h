#pragma once
// 모스링 뽑기 (docs/design/mossling-gacha-growth.md). 순수 로직 — tests/test_gacha.cpp 가 검사한다.
// 종류 40: 일반 20 · 희귀 10 · 전설 5 · 히든 5. 유료 재화 없음, 확률 공개.
// 중복은 별(★, 최대 3) + 별가루(2026-12 결정: 중복으로 모으는 두 번째 재화, 쓰는 곳은 stardust.h · 상점 '별가루' 탭).
#include <cstdint>

namespace gacha {
enum Tier : int { Common, Rare, Legend, Hidden };

constexpr int kCommon = 20, kRare = 10, kLegend = 5, kHidden = 5;
constexpr int kSpecies = kCommon + kRare + kLegend + kHidden; // 40
constexpr int kFirstRare = kCommon, kFirstLegend = kFirstRare + kRare, kFirstHidden = kFirstLegend + kLegend;

constexpr int kCommonPct = 80, kRarePct = 16, kLegendPct = 4; // 공개 확률 (합 100)
constexpr int kPity = 4;          // 일반이 4번 연속이면 다음은 희귀 이상 확정
constexpr int kMaxStars = 3;
// 중복 한 번에 받는 별가루 (등급 순). 이미 ★3 이면 두 배 — 더 오를 별이 없으니 대신 넉넉히
inline constexpr int kDustPerDupe[4] = {2, 5, 12, 12};
constexpr int kSeedBagPrice = 250; // 12마리를 채운 뒤 씨앗 주머니 — 35종 약 32일·전부 ★3 약 50일 (기획서 3장 시뮬레이션)

Tier tier_of(int species);
const char* name(int species, bool ko);
const char* hidden_hint(int hiddenIndex, bool ko); // 도감 '???' 힌트
int moss_variant(int species);                     // 생김새 0~11 (moss_styles.h)

// 히든 조건 판정에 쓰는 지금 상황
struct Context {
    int hour = 12;              // 0~23
    int theme = 0;              // 꾸미기 색 테마 (kit.h)
    int64_t dewAfter = 0;       // 뽑고 난 뒤 이슬 (값을 치른 뒤)
    bool allDecorPlaced = false; // 장식 8종이 모두 정원에
    int minTier = Common;        // 이 등급 이상만 (별가루 씨앗: 희귀 씨앗 Rare · 전설 씨앗 Legend)
    int pity = kPity;            // 일반이 이만큼 연속이면 희귀 이상 확정 (별가루 '행운'으로 줄어든다)
};

struct Collection {
    uint8_t stars[kSpecies] = {}; // 0 = 없음, 1~3
    int sinceRare = 0;            // 일반이 연속으로 나온 횟수 (확정 보정)
    uint32_t rng = 0x9e3779b9u;
    bool owns(int species) const { return species >= 0 && species < kSpecies && stars[species] > 0; }
    int owned_in(Tier t) const;
};

struct Result {
    int species = 0;
    bool isNew = false;
    int stars = 0;  // 뽑은 뒤 그 종류의 별
    int stardust = 0; // 중복이면 별가루 (보유량에 더하는 건 부르는 쪽)
};

// 도감 보너스: 만난 종류마다 모든 이슬 +0.5%, ★3 마다 +0.5% 더 (40종 전부 ★3 이면 +40%)
double dex_bonus(const Collection& c);
// 정원에 나와 있는 모스링 등급 보너스 (모든 이슬): 희귀 +1% · 전설 +3% · 히든 +5% 마리마다 — 귀한 아이를 데려올 이유
inline constexpr double kGardenTierBonus[4] = {0, 0.01, 0.03, 0.05};
double garden_bonus(const int* species, int n);

// 한 번 뽑는다. 히든 조건이 맞고 아직 없는 히든이 있으면 그 히든, 아니면 확률(+확정 보정)
Result roll(Collection& c, const Context& ctx);

// 히든 i(0~4)의 조건이 지금 맞나
bool hidden_condition(int i, const Collection& c, const Context& ctx);
} // namespace gacha
