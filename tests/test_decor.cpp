// 장식 효과 검사 (2026-12-22 결정: "클릭 반응 + 놓으면 효과") — garden_perks · econ 버섯·웅덩이 · 온실 할인.
// 끝에 '전부 사는 데 며칠' 시뮬레이션을 출력한다 (8시간 · 분당 60입력, 싼 것부터 사고 장식은 바로 놓음).
#include <cstdio>
#include <initializer_list>

#include "../src/econ.h"
#include "../src/garden.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

namespace {
Garden with_placed(std::initializer_list<int> kinds) {
    Garden g;
    garden_init(g);
    for (int i = 0; i < 12; ++i) ++g.boughtExpand; // 칸 넉넉히 (64 + 12×16 = 256px → 16칸)
    int cell = 0;
    for (int k : kinds) {
        g.owned = static_cast<uint8_t>(g.owned | (1u << k));
        garden_place(g, k, cell++);
    }
    return g;
}

// 하루 8시간 · 분당 60입력을 8Hz 로. 반환: 전부 사기까지 PC 를 쓴 시간(시간 단위), 못 끝내면 -1
double hours_to_buy_all(bool useEffects) {
    econ::State eco;
    Garden g;
    garden_init(g);
    int mosslings = 1;
    double now = 0;
    for (int day = 1; day <= 60; ++day) {
        for (int t = 0; t < 8 * 3600 * 8; ++t) {
            now += 0.125;
            const econ::Perks p = useEffects ? garden_perks(g, false) : econ::Perks{};
            econ::on_inputs(eco, (t % 8 == 0) ? 1 : 0, now, day, mosslings, p);
            econ::on_time(eco, 0.125, now, mosslings, p);
            if (t % 80) continue; // 10초마다 장보기: 가장 싼 것부터
            for (;;) {
                long long best = -1;
                int what = -1;
                auto consider = [&](long long price, int id) { if (price >= 0 && (best < 0 || price < best)) { best = price; what = id; } };
                if (g.boughtExpand < econ::kMaxExpand) consider(garden_price_expand(g), 100);
                if (g.boughtAdopt < econ::kMaxAdopt) consider(garden_price_adopt(g), 101);
                for (int k = 0; k < econ::kDecorCount; ++k)
                    if (!g.has_decor(k) && garden_free_cell(g) >= 0) consider(econ::price_decor(k), k);
                if (what < 0) return (day - 1) * 8 + t / (8.0 * 3600 * 8) * 8; // 다 샀다
                if (eco.dew < best) break;
                if (what == 100) garden_buy_expand(eco, g);
                else if (what == 101) { garden_buy_adopt(eco, g); ++mosslings; }
                else if (garden_buy_decor(eco, g, what) == Buy::Ok) garden_place(g, what, garden_free_cell(g));
            }
        }
        now += 16 * 3600; // 밤 (PC 꺼짐)
    }
    return -1;
}
} // namespace

int main() {
    // 놓여 있지 않으면 효과 없음 (가지고만 있어도 안 됨)
    {
        Garden g = with_placed({});
        g.owned = 0xff;
        const econ::Perks p = garden_perks(g, true);
        CHECK(!p.mushroom && !p.puddle);
        CHECK(p.clickCooldown == econ::kClickBonusCooldown);
        CHECK(p.passiveSec == econ::kPassiveSec);
        CHECK(p.softCapDew == econ::kSoftCapDew);
        CHECK(p.bonusPerMoss == econ::kBonusPerMossling);
    }
    // 장식별 효과
    {
        CHECK(garden_perks(with_placed({kMushroom}), false).mushroom);
        CHECK(garden_perks(with_placed({kPebble}), false).clickCooldown == 1);
        CHECK(garden_perks(with_placed({kPuddle}), false).puddle);
        CHECK(garden_perks(with_placed({kFern}), false).softCapDew == econ::kSoftCapDew + 100);
        CHECK(garden_perks(with_placed({kBench}), false).bonusPerMoss == econ::kBonusPerMossling + 0.01);
        CHECK(garden_perks(with_placed({kWindmill}), false).passiveSec == econ::kPassiveSec * 0.85);
    }
    // 등불: 밤 + 켜짐일 때만, 풍차와 겹치면 75 ÷ 1.25 = 60
    {
        Garden g = with_placed({kLantern});
        CHECK(garden_perks(g, false).passiveSec == econ::kPassiveSec);
        CHECK(garden_perks(g, true).passiveSec == econ::kPassiveSec / 1.25);
        g.lanternLit = false;
        CHECK(garden_perks(g, true).passiveSec == econ::kPassiveSec);
        CHECK(garden_perks(with_placed({kLantern, kWindmill}), true).passiveSec == econ::kPassiveSec * 0.85 / 1.25);
        // 업그레이드를 주면 장식 효과 위에 더한다
        int upg[econ::kUpgCount] = {0, 5, 0, 2, 0};
        CHECK(garden_perks(with_placed({kFern}), false, &upg).softCapDew == econ::kSoftCapDew + 100 + 200);
        CHECK(garden_perks(with_placed({}), false, &upg).passiveSec == 30);
    }
    // 온실: 넓히기·입양 10% 할인 (내림), 놓였을 때만
    {
        Garden g = with_placed({});
        g.boughtExpand = 5;
        g.boughtAdopt = 2;
        CHECK(garden_price_expand(g) == 60);
        CHECK(garden_price_adopt(g) == 69);
        g.owned = static_cast<uint8_t>(1u << kGreenhouse);
        garden_place(g, kGreenhouse, 0);
        CHECK(garden_price_expand(g) == 54); // 60 × 0.9
        CHECK(garden_price_adopt(g) == 62);  // 69 × 0.9 = 62.1
    }
    // 버섯: 놓여 있어야 하고 5분 쿨다운
    {
        econ::State s;
        econ::Perks off, on;
        on.mushroom = true;
        CHECK(!econ::on_click_mushroom(s, 0, off));
        CHECK(econ::on_click_mushroom(s, 10, on) && s.dew == econ::kMushroomDew);
        CHECK(!econ::on_click_mushroom(s, 10 + 299, on));
        CHECK(econ::on_click_mushroom(s, 10 + 300, on) && s.dew == 2 * econ::kMushroomDew);
    }
    // 조약돌: 이슬 클릭 쿨다운 1초
    {
        econ::State s;
        econ::Perks p;
        p.clickCooldown = 1;
        CHECK(econ::on_click_dew(s, 0, p));
        CHECK(econ::on_click_dew(s, 1.0, p));
        CHECK(!econ::on_click_dew(s, 1.5, econ::Perks{}));
    }
    // 웅덩이: 쓰는 중이 아닐 때만 270초마다 1, 최대 20, 클릭하면 수확
    {
        econ::State s;
        econ::Perks p;
        p.puddle = true;
        econ::on_inputs(s, 1, 0, 1, 1, p); // 마지막 입력 0초
        econ::on_time(s, 270, 200, 1, p);  // 아직 쓰는 중 (5분 안)
        CHECK(s.puddle == 0);
        for (int i = 0; i < 30; ++i) econ::on_time(s, 270, 1000 + i * 270.0, 1, p);
        CHECK(s.puddle == econ::kPuddleMax);
        const long long before = s.dew;
        CHECK(econ::collect_puddle(s) == econ::kPuddleMax);
        CHECK(s.dew == before + econ::kPuddleMax && s.puddle == 0);
        econ::State t;
        for (int i = 0; i < 5; ++i) econ::on_time(t, 270, 1000 + i * 270.0, 1, econ::Perks{});
        CHECK(t.puddle == 0); // 웅덩이 없으면 안 고임
    }
    // 밸런스: 효과가 있으면 전부 사는 날이 줄어야 한다
    {
        const double base = hours_to_buy_all(false), boosted = hours_to_buy_all(true);
        std::printf("전부 사기까지: 효과 없음 %.1f시간 → 장식 효과 %.1f시간\n", base, boosted);
        CHECK(base > 0 && boosted > 0 && boosted < base);
    }
    std::printf("decor: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
