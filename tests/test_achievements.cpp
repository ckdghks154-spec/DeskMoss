// 업적 조건 경계값과 "이미 달성한 업적은 다시 안 나온다" 검사 (기획안 10장 4번).
#include "../src/achievements.h"

#include <cstdio>
#include <cstring>

static int gPass = 0;
static int gFail = 0;

#define CHECK(cond) \
    do { \
        if (cond) { \
            ++gPass; \
        } else { \
            ++gFail; \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        } \
    } while (0)

static uint32_t bit(int a) {
    return uint32_t{1} << a;
}

static Garden make_garden() {
    Garden g{};
    garden_init(g);
    return g;
}

static uint8_t all_decor() {
    using namespace econ;
    return static_cast<uint8_t>((uint32_t{1} << kDecorCount) - 1u);
}

static Garden lantern_garden() {
    Garden g = make_garden();
    g.owned = 1u << kLanternKind;
    garden_place(g, kLanternKind, 0);
    return g;
}

static void expect_earned(econ::State& e, const Garden& g, int a) {
    const uint32_t b = bit(a);
    CHECK(ach_check(e, g) == b);
    e.achDone |= b;
    CHECK(ach_check(e, g) == 0);
}

int main() {
    {
        econ::State e{}; Garden g = make_garden();
        CHECK(ach_check(e, g) == 0);
    }
    {
        econ::State e{}; Garden g = make_garden();
        e.totalDew = 0; CHECK(ach_check(e, g) == 0);
        e.totalDew = 1; expect_earned(e, g, ACH_FIRST_DEW);
    }
    {
        econ::State e{}; Garden g = make_garden();
        e.achDone = bit(ACH_FIRST_DEW); e.totalDew = 999;
        CHECK(ach_check(e, g) == 0);
        e.totalDew = 1000; expect_earned(e, g, ACH_DEW_1K);
    }
    {
        econ::State e{}; Garden g = make_garden();
        e.achDone = bit(ACH_FIRST_DEW) | bit(ACH_DEW_1K); e.totalDew = 9999;
        CHECK(ach_check(e, g) == 0);
        e.totalDew = 10000; expect_earned(e, g, ACH_DEW_10K);
    }
    {
        econ::State e{}; Garden g = make_garden();
        g.boughtExpand = 7; CHECK(ach_check(e, g) == 0);
        g.boughtExpand = 8; expect_earned(e, g, ACH_GARDEN_HALF);
    }
    {
        econ::State e{}; Garden g = make_garden();
        e.achDone = bit(ACH_GARDEN_HALF); g.boughtExpand = econ::kMaxExpand - 1;
        CHECK(ach_check(e, g) == 0);
        g.boughtExpand = econ::kMaxExpand; expect_earned(e, g, ACH_GARDEN_FULL);
    }
    {
        econ::State e{}; Garden g = make_garden();
        CHECK(ach_check(e, g) == 0);
        g.boughtAdopt = 1; expect_earned(e, g, ACH_FIRST_FRIEND);
    }
    {
        econ::State e{}; Garden g = make_garden();
        e.achDone = bit(ACH_FIRST_FRIEND); g.boughtAdopt = econ::kMaxAdopt - 1;
        CHECK(ach_check(e, g) == 0);
        g.boughtAdopt = econ::kMaxAdopt; expect_earned(e, g, ACH_FULL_FAMILY);
    }
    {
        econ::State e{}; Garden g = make_garden();
        g.owned = all_decor() & 0xFE; CHECK(ach_check(e, g) == 0);
        g.owned = all_decor(); expect_earned(e, g, ACH_DECORATOR);
    }
    {
        econ::State e{}; Garden g = make_garden();
        e.nightSec = 1799.999; CHECK(ach_check(e, g) == 0);
        e.nightSec = 1800.0; expect_earned(e, g, ACH_NIGHT_OWL);
    }
    {
        econ::State e{}; Garden g = make_garden();
        e.pets = kPetterCount - 1; CHECK(ach_check(e, g) == 0);
        e.pets = kPetterCount; expect_earned(e, g, ACH_PETTER);
    }

    const char* ids[ACH_COUNT] = {
        "ACH_FIRST_DEW", "ACH_DEW_1K", "ACH_DEW_10K", "ACH_GARDEN_HALF", "ACH_GARDEN_FULL",
        "ACH_FIRST_FRIEND", "ACH_FULL_FAMILY", "ACH_DECORATOR", "ACH_NIGHT_OWL", "ACH_PETTER"
    };
    for (int i = 0; i < ACH_COUNT; ++i) CHECK(std::strcmp(ach_id(i), ids[i]) == 0);
    CHECK(std::strcmp(ach_id(-1), "") == 0 && std::strcmp(ach_id(ACH_COUNT), "") == 0);

    {
        econ::State e{}; Garden g = lantern_garden();
        CHECK(g.is_placed(kLanternKind));
        ach_on_time(e, 10.0, false, g); CHECK(e.nightSec == 0.0);
    }
    {
        econ::State e{}; Garden g = make_garden();
        ach_on_time(e, 10.0, true, g); CHECK(e.nightSec == 0.0);
    }
    {
        econ::State e{}; Garden g = make_garden();
        g.owned = 1u << kLanternKind; CHECK(!g.is_placed(kLanternKind));
        ach_on_time(e, 10.0, true, g); CHECK(e.nightSec == 0.0);
    }
    {
        econ::State e{}; Garden g = lantern_garden();
        CHECK(g.is_placed(kLanternKind));
        for (int i = 0; i < kNightOwlSec; ++i) ach_on_time(e, 1.0, true, g);
        CHECK(e.nightSec == static_cast<double>(kNightOwlSec));
        CHECK(ach_check(e, g) == bit(ACH_NIGHT_OWL));
        ach_on_time(e, 100.0, true, g); CHECK(e.nightSec == static_cast<double>(kNightOwlSec));
    }
    {
        econ::State e{}; Garden g = lantern_garden();
        e.nightSec = 5.0;
        g.lanternLit = false; // 클릭해서 끈 등불은 세지 않는다 (#38)
        ach_on_time(e, 1.0, true, g); CHECK(e.nightSec == 5.0);
        g.lanternLit = true;
        ach_on_time(e, -2.0, true, g); CHECK(e.nightSec == 5.0);
        ach_on_time(e, 0.0, true, g); CHECK(e.nightSec == 5.0);
        ach_on_time(e, 2.5, true, g); CHECK(e.nightSec == 7.5);
    }

    static_assert(kLanternKind == 2, "장식 번호 2 = 등불 (econ.h 의 장식 순서)");

    std::printf("achievements: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
