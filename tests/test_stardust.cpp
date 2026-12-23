// 별가루 품목 검사 (stardust.h): 값 · 사기 · 축복·행운 상한 · 반짝이는 정원 켜고 끄기 · perks_now.
#include <cstdio>

#include "../src/stardust.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

int main() {
    econ::State s;
    Kit k;
    int seeds[2] = {};
    // 별가루가 모자라면 아무것도 안 바뀐다
    CHECK(dust::buy(dust::kRareSeed, s, k, seeds) == dust::Buy::NoDust && seeds[0] == 0);
    s.stardust = 1000;
    CHECK(dust::buy(dust::kRareSeed, s, k, seeds) == dust::Buy::Ok && seeds[0] == 1 && s.stardust == 1000 - dust::kRareSeedPrice);
    CHECK(dust::buy(dust::kLegendSeed, s, k, seeds) == dust::Buy::Ok && seeds[1] == 1);
    CHECK(s.dew == 0); // 이슬은 안 쓴다

    // 축복: 단계마다 비싸지고 최대에서 멈춘다
    for (int l = 1; l < dust::kBlessMax; ++l) CHECK(dust::bless_price(l) > dust::bless_price(l - 1));
    s.stardust = 1000000;
    for (int i = 0; i < 20; ++i) dust::buy(dust::kBlessing, s, k, seeds);
    CHECK(s.blessing == dust::kBlessMax && dust::price(dust::kBlessing, s, k) == -1);
    CHECK(dust::buy(dust::kBlessing, s, k, seeds) == dust::Buy::Maxed);

    // 행운: 확정 보정 4 → 2
    CHECK(dust::pity(s) == gacha::kPity);
    dust::buy(dust::kLuck, s, k, seeds);
    dust::buy(dust::kLuck, s, k, seeds);
    CHECK(s.luck == dust::kLuckMax && dust::pity(s) == gacha::kPity - 2);
    CHECK(dust::buy(dust::kLuck, s, k, seeds) == dust::Buy::Maxed);

    // 반짝이는 정원: 사면 켜지고, 그 뒤로 누르면 껐다 켰다 (별가루 안 씀)
    CHECK(dust::buy(dust::kSparkle, s, k, seeds) == dust::Buy::Ok && k.sparkleOwned && k.sparkle);
    const long long left = s.stardust;
    CHECK(dust::buy(dust::kSparkle, s, k, seeds) == dust::Buy::Toggled && !k.sparkle && s.stardust == left);
    CHECK(dust::buy(dust::kSparkle, s, k, seeds) == dust::Buy::Toggled && k.sparkle);
    CHECK(dust::buy(dust::kItems, s, k, seeds) == dust::Buy::BadKind);

    // 모든 이슬 배율 = 1 + 축복 3%×10 + 도감 보너스, perks_now 가 넣어 준다
    gacha::Collection c;
    c.stars[0] = 1;
    const double m = dust::all_mult(s, c);
    CHECK(m > 1.304 && m < 1.306);
    Garden g;
    garden_init(g);
    CHECK(perks_now(g, false, s, c).allMult == m);
    econ::State a, b;
    econ::Perks plain, boosted = perks_now(g, false, s, c);
    boosted.inputMult = 1;
    for (int i = 0; i < 100; ++i) {
        econ::on_inputs(a, 40, i * 60.0, 1, 0, plain);
        econ::on_inputs(b, 40, i * 60.0, 1, 0, boosted);
    }
    CHECK(a.dew == 100 && b.dew == 130); // 입력 이슬에 곱해진다

    std::printf("stardust: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
