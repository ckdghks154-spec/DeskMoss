// 상점 구매·장식 배치 검사 (기획안 5.3·10장 M4 "모든 품목을 살 수 있고 가격 공식대로 오른다").
#include <cstdint>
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
        const long long want[econ::kDecorCount] = {30, 80, 180, 350, 600, 900, 1300, 1800};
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
        s.dew = 2000;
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
        // 정원을 넓히면 왼쪽 끝에 빈 칸이 생기고, 놓은 장식은 화면에서 제자리다 (왼쪽부터 세는 칸 번호만 +1)
        CHECK(garden_buy_expand(s, g) == Buy::Ok);
        CHECK(g.cells() == 5 && garden_free_cell(g) == 0);
        for (int k = 0; k < 4; ++k) CHECK(garden_decor_at(g, k + 1) == k);
        CHECK(garden_buy_decor(s, g, 4) == Buy::Ok);
        CHECK(garden_place(g, 4, 0));
        // 집어서 다른 칸으로 옮기기
        CHECK(garden_pickup(g, 1) == 0);
        CHECK(garden_decor_at(g, 1) == -1 && !g.is_placed(0));
        CHECK(!garden_place(g, 0, 2)); // 이미 다른 장식이 있는 칸
        CHECK(garden_place(g, 0, 1));
        CHECK(garden_pickup(g, 4) == 3);
        CHECK(garden_pickup(g, 4) == -1);
        CHECK(!garden_place(g, 3, -1)); // 범위 밖
        CHECK(!garden_place(g, 3, 5));  // 정원 밖 칸
        CHECK(!garden_place(g, 3, 99)); // 범위 밖
        CHECK(garden_can_place(g, 3, 4));
    }
    // 첫날 목표 (경제 개편): 평균 사용자의 하루(약 970개)로 넓히기 8회 + 입양 4회 = 629개, 남은 이슬로 장식·업그레이드
    {
        Garden g;
        garden_init(g);
        econ::State s;
        s.dew = 970;
        int ok = 0;
        for (int i = 0; i < 8; ++i) ok += garden_buy_expand(s, g) == Buy::Ok;
        for (int i = 0; i < 4; ++i) ok += garden_buy_adopt(s, g) == Buy::Ok;
        CHECK(ok == 12);
        CHECK(970 - s.dew == 629);
        CHECK(g.width() == 64 + 8 * 16);
        CHECK(garden_buy_decor(s, g, 0) == Buy::Ok && garden_buy_decor(s, g, 1) == Buy::Ok);
        CHECK(econ::buy_upgrade(s, econ::kUpgHands) == econ::UpgBuy::Ok);
    }
    // 장식이 2주에 걸쳐 나오는지: 평균 사용자(8시간·분당 35번)가 살 수 있는 가장 싼 것부터 산다 (기획안 5.3)
    {
        Garden g;
        garden_init(g);
        econ::State s;
        int lastDecorDay = 0, firstWeek = 0, decor = 0;
        double now = 0;
        for (int day = 1; day <= 40 && decor < econ::kDecorCount; ++day) {
            for (int m = 0; m < 8 * 60; ++m, now += 60) {
                econ::on_inputs(s, 35, now, day, 1 + g.boughtAdopt);
                econ::on_time(s, 60, now, 1 + g.boughtAdopt);
                for (;;) {
                    const int64_t pd = decor < econ::kDecorCount ? econ::price_decor(decor) : INT64_MAX;
                    const int64_t pe = g.boughtExpand < econ::kMaxExpand ? garden_price_expand(g) : INT64_MAX;
                    const int64_t pa = g.boughtAdopt < econ::kMaxAdopt ? garden_price_adopt(g) : INT64_MAX;
                    if (pd <= pe && pd <= pa) {
                        if (garden_buy_decor(s, g, decor) != Buy::Ok) break;
                        garden_place(g, decor, garden_free_cell(g));
                        ++decor;
                        lastDecorDay = day;
                        if (day <= 7) ++firstWeek;
                    } else if ((pe <= pa ? garden_buy_expand(s, g) : garden_buy_adopt(s, g)) != Buy::Ok) break;
                }
            }
        }
        // 업그레이드 없이 장식·정원만 사는 경우 — 업그레이드까지 사면 더 늦어진다 (tools/econ_sim.py: 약 11일째)
        std::printf("밸런스: 평균 사용자 — 장식 첫 주 %d종, 마지막 장식 %d일째 (목표 8~14일째)\n", firstWeek, lastDecorDay);
        CHECK(decor == econ::kDecorCount);
        CHECK(firstWeek >= 4 && firstWeek <= 7);
        CHECK(lastDecorDay >= 8 && lastDecorDay <= 14);
    }

    std::printf("garden 검사: 통과 %d, 실패 %d\n", gPass, gFail);
    return gFail ? 1 : 0;
}
