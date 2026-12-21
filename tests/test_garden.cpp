// 상점 구매·장식 배치 검사 (기획안 5.3·10장 M4 "모든 품목을 살 수 있고 가격 공식대로 오른다").
#include <cstdio>

#include "../src/econ.h"
#include "../src/garden.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

int main() {
    // 장식 8종 고정 가격 (기획안 5.3)
    {
        const long long want[econ::kDecorCount] = {30, 40, 80, 120, 160, 220, 300, 450};
        for (int k = 0; k < econ::kDecorCount; ++k) CHECK(econ::price_decor(k) == want[k]);
        CHECK(econ::price_decor(-1) == -1);
        CHECK(econ::price_decor(econ::kDecorCount) == -1);
    }
    // 처음 정원: 64px = 4칸
    {
        Garden g;
        garden_init(g);
        CHECK(g.width() == 64);
        CHECK(g.cells() == 4);
        CHECK(garden_free_cell(g) == 0);
        CHECK(garden_placed_count(g) == 0);
        CHECK(garden_decor_at(g, 0) == -1);
    }
    // 넓히기: 가격 공식대로 오르고, 이슬이 모자라면 실패, 최대 16번 → 320px
    {
        Garden g;
        garden_init(g);
        econ::State s;
        s.dew = 10;
        CHECK(garden_buy_expand(s, g) == Buy::NoDew);
        CHECK(s.dew == 10 && g.boughtExpand == 0);
        s.dew = 1000000;
        long long spent = 0;
        for (int n = 0; n < econ::kMaxExpand; ++n) {
            long long price = econ::price_expand(n);
            CHECK(garden_price_expand(g) == price);
            CHECK(garden_buy_expand(s, g) == Buy::Ok);
            spent += price;
        }
        CHECK(s.dew == 1000000 - spent);
        CHECK(g.width() == 320 && g.cells() == kMaxCells);
        CHECK(garden_buy_expand(s, g) == Buy::Maxed);
    }
    // 입양: 최대 11번(처음 1마리 + 11 = 12마리)
    {
        Garden g;
        garden_init(g);
        econ::State s;
        s.dew = 5;
        CHECK(garden_buy_adopt(s, g) == Buy::NoDew);
        s.dew = 1000000;
        long long spent = 0;
        for (int n = 0; n < econ::kMaxAdopt; ++n) {
            long long price = econ::price_adopt(n);
            CHECK(garden_price_adopt(g) == price);
            CHECK(garden_buy_adopt(s, g) == Buy::Ok);
            spent += price;
        }
        CHECK(s.dew == 1000000 - spent);
        CHECK(g.boughtAdopt == 11);
        CHECK(garden_buy_adopt(s, g) == Buy::Maxed);
    }
    // 장식 구매: 종류별 1개, 빈 칸이 있어야 산다
    {
        Garden g;
        garden_init(g);
        econ::State s;
        s.dew = 29;
        CHECK(garden_buy_decor(s, g, 0) == Buy::NoDew);
        s.dew = 30;
        CHECK(garden_buy_decor(s, g, 0) == Buy::Ok);
        CHECK(s.dew == 0);
        CHECK(g.has_decor(0) && !g.is_placed(0));
        CHECK(garden_buy_decor(s, g, 0) == Buy::Owned);
        CHECK(garden_buy_decor(s, g, 99) == Buy::BadKind);
        CHECK(garden_place(g, 0, 0));
        CHECK(!garden_place(g, 0, 1)); // 이미 놓은 장식은 다시 못 놓는다
        CHECK(garden_decor_at(g, 0) == 0);
        CHECK(garden_free_cell(g) == 1);
        // 4칸을 다 채우면 새 장식은 못 산다
        s.dew = 1000;
        CHECK(garden_buy_decor(s, g, 1) == Buy::Ok);
        CHECK(garden_place(g, 1, 1));
        CHECK(garden_buy_decor(s, g, 2) == Buy::Ok);
        CHECK(garden_place(g, 2, 2));
        CHECK(garden_buy_decor(s, g, 3) == Buy::Ok);
        CHECK(garden_place(g, 3, 3));
        CHECK(garden_free_cell(g) == -1);
        CHECK(garden_placed_count(g) == 4);
        const int64_t before = s.dew;
        CHECK(garden_buy_decor(s, g, 4) == Buy::NoSpace);
        CHECK(s.dew == before);
        // 정원을 넓히면 빈 칸이 생긴다
        CHECK(garden_buy_expand(s, g) == Buy::Ok);
        CHECK(g.cells() == 5 && garden_free_cell(g) == 4);
        CHECK(garden_buy_decor(s, g, 4) == Buy::Ok);
        CHECK(garden_place(g, 4, 4));
        // 집어서 다른 칸으로 옮기기
        CHECK(garden_pickup(g, 0) == 0);
        CHECK(garden_decor_at(g, 0) == -1 && !g.is_placed(0));
        CHECK(!garden_place(g, 0, 1)); // 이미 다른 장식이 있는 칸
        CHECK(garden_place(g, 0, 0));
        CHECK(garden_pickup(g, 3) == 3);
        CHECK(garden_pickup(g, 3) == -1);
        CHECK(!garden_place(g, 3, -1)); // 범위 밖
        CHECK(!garden_place(g, 3, 5));  // 정원 밖 칸
        CHECK(!garden_place(g, 3, 99)); // 범위 밖
        CHECK(garden_can_place(g, 3, 3));
    }
    // 첫날 목표: 8시간 가상 하루(967개)로 넓히기 6회 + 입양 3회 = 656개 (기획안 5.3)
    {
        Garden g;
        garden_init(g);
        econ::State s;
        s.dew = 967;
        int ok = 0;
        for (int i = 0; i < 6; ++i) ok += garden_buy_expand(s, g) == Buy::Ok;
        for (int i = 0; i < 3; ++i) ok += garden_buy_adopt(s, g) == Buy::Ok;
        CHECK(ok == 9);
        CHECK(967 - s.dew == 656);
        CHECK(g.width() == 64 + 6 * 16);
        CHECK(s.dew >= 30); // 남은 이슬로 가장 싼 장식(버섯 30)을 살 수 있다
        CHECK(garden_buy_decor(s, g, 0) == Buy::Ok);
    }

    std::printf("garden 검사: 통과 %d, 실패 %d\n", gPass, gFail);
    return gFail ? 1 : 0;
}
