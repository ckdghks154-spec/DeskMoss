// 넓히기 성장 애니메이션 순수 로직 테스트. 외부 라이브러리 없음
#include <cstdio>
#include <initializer_list>

#include "../src/garden_grow.h"

namespace {
int gPass = 0, gFail = 0;

void check(bool ok, const char* expr, int line) {
    if (ok) ++gPass;
    else {
        ++gFail;
        std::printf("FAIL %d: %s\n", line, expr);
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

int absi(int v) { return v < 0 ? -v : v; }

void TestDelayEnds() {
    CHECK(kGrowSweep == 8 && kGrowRise == 5 && kGrowHop == 3);
    CHECK(kGrowTicks == 16);
    CHECK(grow_delay(80, 10, 80) == 0);              // 오른쪽 끝(이음매) = hi
    CHECK(grow_delay(10, 10, 80) == kGrowSweep);     // 새 왼쪽 끝 = lo
    CHECK(grow_delay(42, 42, 42) == 0);              // lo == hi 안전
    int prev = kGrowSweep + 1;
    for (int x = 10; x <= 80; ++x) {
        int d = grow_delay(x, 10, 80);
        CHECK(d >= 0 && d <= kGrowSweep);
        CHECK(d <= prev); // 왼쪽에서 오른쪽으로 갈수록 빨라진다
        prev = d;
    }
}

void TestOffsetEnds() {
    for (int drop : {21, -6}) {
        for (int delay = 0; delay <= kGrowSweep; ++delay) {
            for (int t = 0; t <= delay; ++t) CHECK(grow_offset(t, delay, drop) == drop);
            for (int t = delay + kGrowRise; t <= kGrowTicks + 4; ++t)
                CHECK(grow_offset(t, delay, drop) == 0);
        }
    }
}

void TestOffsetMonotonic() {
    for (int drop : {21, -6}) {
        for (int delay : {0, 3, 8}) {
            int prev = absi(grow_offset(0, delay, drop));
            for (int t = 1; t <= kGrowTicks; ++t) {
                int v = grow_offset(t, delay, drop);
                int a = absi(v);
                CHECK(a <= prev); // 절댓값은 줄기만 한다
                if (v != 0) CHECK((v < 0) == (drop < 0));
                prev = a;
            }
            CHECK(prev == 0);
        }
    }
}

void TestRangeFinishedAtGrowTicks() {
    const int lo = 100, hi = 127; // 28px 범위
    for (int x = lo; x <= hi; ++x) {
        int d = grow_delay(x, lo, hi);
        CHECK(grow_offset(kGrowTicks, d, 21) == 0);
        CHECK(grow_offset(kGrowTicks, d, -6) == 0);
        CHECK(grow_hop(kGrowTicks, d) == 0);
    }
}

void TestHop() {
    const int delay = 4;
    const int start = delay + kGrowRise;
    CHECK(grow_hop(0, delay) == -1);
    CHECK(grow_hop(start - 1, delay) == -1);
    CHECK(grow_hop(start, delay) == 2);
    CHECK(grow_hop(start + 1, delay) == 3);
    CHECK(grow_hop(start + 2, delay) == 1);
    CHECK(grow_hop(start + 3, delay) == 0);
    CHECK(grow_hop(start + 10, delay) == 0);
}
} // namespace

int main() {
    TestDelayEnds();
    TestOffsetEnds();
    TestOffsetMonotonic();
    TestRangeFinishedAtGrowTicks();
    TestHop();
    std::printf("growth: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
