// 모스링 뽑기 검사: 확률 분포 · 확정 보정 · 히든 조건 · 별과 환급.
#include <cstdio>

#include "../src/gacha.h"
#include "../src/growth.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

using namespace gacha;

int main() {
    // 표 구성
    CHECK(kSpecies == 40);
    CHECK(kCommonPct + kRarePct + kLegendPct == 100);
    CHECK(tier_of(0) == Common && tier_of(19) == Common && tier_of(20) == Rare && tier_of(29) == Rare);
    CHECK(tier_of(30) == Legend && tier_of(34) == Legend && tier_of(35) == Hidden && tier_of(39) == Hidden);
    for (int sp = 0; sp < kSpecies; ++sp) {
        CHECK(name(sp, true)[0] != '\0' && name(sp, false)[0] != '\0');
        CHECK(sp < 12 ? moss_variant(sp) == sp : moss_variant(sp) >= 0 && moss_variant(sp) <= 3);
    }

    // 분포 (히든 조건 없음): 확정 보정 때문에 희귀 이상 실제 비율은 1 / Σ0.8^k(k<5) ≈ 29.7%
    {
        Collection c;
        c.rng = 12345;
        Context ctx;
        const int N = 200000;
        int tiers[4] = {}, maxRun = 0, run = 0;
        for (int i = 0; i < N; ++i) {
            for (uint8_t& s : c.stars) s = 0; // 히든 '무지개'(일반 전부)가 켜지지 않게
            const Result r = roll(c, ctx);
            ++tiers[tier_of(r.species)];
            run = tier_of(r.species) == Common ? run + 1 : 0;
            if (run > maxRun) maxRun = run;
        }
        const double rarePlus = static_cast<double>(tiers[Rare] + tiers[Legend]) / N;
        const double legendShare = static_cast<double>(tiers[Legend]) / (tiers[Rare] + tiers[Legend]);
        std::printf("희귀 이상 실제 비율 %.3f, 그중 전설 %.3f, 일반 최장 연속 %d\n", rarePlus, legendShare, maxRun);
        CHECK(rarePlus > 0.287 && rarePlus < 0.307);
        CHECK(legendShare > 0.18 && legendShare < 0.22);
        CHECK(maxRun == kPity);       // 4번 넘게 연속으로 일반이 나오지 않는다
        CHECK(tiers[Hidden] == 0);
    }

    // 종류별로 고르게 (일반 20종 각각 나온다)
    {
        Collection c;
        Context ctx;
        int seen = 0;
        for (int i = 0; i < 5000; ++i) roll(c, ctx);
        for (int sp = 0; sp < kSpecies; ++sp)
            if (tier_of(sp) != Hidden && c.stars[sp]) ++seen;
        CHECK(seen == kCommon + kRare + kLegend);
    }

    // 히든 조건: 맞으면 그 히든, 한 번만
    {
        Context night;
        night.hour = 3;
        Collection c;
        CHECK(roll(c, night).species == kFirstHidden + 0);
        CHECK(roll(c, night).species != kFirstHidden + 0); // 이미 있음 → 확률로
        Context h4;
        h4.hour = 4;
        CHECK(!hidden_condition(0, c, h4));

        Context snow;
        snow.theme = 3;
        CHECK(roll(c, snow).species == kFirstHidden + 1);

        Context lucky;
        lucky.dewAfter = 2777;
        CHECK(roll(c, lucky).species == kFirstHidden + 2);
        lucky.dewAfter = 2778;
        CHECK(!hidden_condition(2, c, lucky));

        Context full;
        full.allDecorPlaced = true;
        CHECK(roll(c, full).species == kFirstHidden + 3);

        Collection all;
        for (int sp = 0; sp < kCommon; ++sp) all.stars[sp] = 1;
        CHECK(roll(all, Context{}).species == kFirstHidden + 4);
    }

    // 별: 새로 → ★1, 중복 → ★2·★3, 그 뒤는 이슬 환급
    {
        Collection c;
        Context night;
        night.hour = 2;
        const Result r = roll(c, night);
        CHECK(r.isNew && r.stars == 1 && r.refund == 0);

        Collection d;
        d.stars[0] = 2;
        int got3 = 0, refunds = 0, other = 0;
        for (int i = 0; i < 3000; ++i) {
            const Result x = roll(d, Context{});
            if (x.species != 0) { ++other; continue; }
            if (x.stars == 3 && x.refund == 0) ++got3;
            else if (x.stars == 3 && x.refund == kStarRefund) ++refunds;
        }
        CHECK(got3 == 1);           // 2 → 3 은 한 번
        CHECK(refunds > 0);         // 그 뒤로는 환급
        CHECK(d.stars[0] == kMaxStars);
        CHECK(other > 0);
    }

    // 밸런스 회귀: 도감 모으기에 드는 뽑기 횟수 (씨앗 주머니 250 기준 기획서 3장 시뮬레이션의 바탕)
    // 200판 평균 — 35종 약 217회, 전부 ★3 약 456회 (같은 로직을 Python 으로 옮겨 확인, 2026-12-22).
    // 확률·확정 보정·별 규칙을 바꿔 이 범위를 벗어나면 기획서 표와 kSeedBagPrice 를 다시 맞출 것.
    {
        auto rollsTo = [](uint32_t seed, bool allStars) {
            Collection c;
            c.rng = seed;
            for (int n = 1;; ++n) {
                roll(c, Context{});
                bool done = true;
                for (int sp = 0; sp < kFirstHidden && done; ++sp)
                    done = allStars ? c.stars[sp] == kMaxStars : c.stars[sp] > 0;
                if (done) return n;
            }
        };
        const int runs = 200;
        double dex = 0, star3 = 0;
        for (int k = 0; k < runs; ++k) {
            const uint32_t seed = 1000u + static_cast<uint32_t>(k) * 7919u;
            dex += rollsTo(seed, false);
            star3 += rollsTo(seed, true);
        }
        dex /= runs;
        star3 /= runs;
        std::printf("35종까지 평균 %.1f회, 전부 ★3 평균 %.1f회\n", dex, star3);
        CHECK(dex > 190 && dex < 245);
        CHECK(star3 > 410 && star3 < 500);
    }

    // 함께 자라기: 5시간 · 20시간 경계
    CHECK(growth_stage(0) == 0);
    CHECK(growth_stage(kGrowStage1Sec - 1) == 0 && growth_stage(kGrowStage1Sec) == 1);
    CHECK(growth_stage(kGrowStage2Sec - 1) == 1 && growth_stage(kGrowStage2Sec) == 2);
    CHECK(growth_stage(1e9) == 2);

    std::printf("gacha: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
