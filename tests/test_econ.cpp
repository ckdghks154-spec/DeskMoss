// 경제 검사 (기획안 10장). 외부 라이브러리 없이 작은 매크로로 (R4).
#include <cstdio>

#include "../src/econ.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

// 가상 하루: hours 시간 동안 분당 perMin 번 입력 (매초 고르게), 모스링 m 마리
static long long SimDay(double hours, int perMin, int m) {
    econ::State s;
    double t = 0, end = hours * 3600;
    double carry = 0;
    while (t < end) {
        carry += perMin / 60.0;
        int n = static_cast<int>(carry);
        carry -= n;
        econ::on_inputs(s, n, t, 20261221, m);
        econ::on_time(s, 1.0, t, m);
        t += 1;
    }
    return s.dew;
}

int main() {
    // 가격 공식 n = 0, 1, 15
    CHECK(econ::price_expand(0) == 25);
    CHECK(econ::price_expand(1) == 33);    // 33.75
    CHECK(econ::price_expand(15) == 2253); // 25 × 1.35^15 = 2253.96…
    CHECK(econ::price_adopt(0) == 60);
    CHECK(econ::price_adopt(1) == 93);     // 93.0
    CHECK(econ::price_adopt(11) == 7443);  // 60 × 1.55^11 = 7443.89…

    // 50번에 1개
    {
        econ::State s;
        CHECK(econ::on_inputs(s, 49, 0, 1, 0) == 0);
        CHECK(econ::on_inputs(s, 1, 1, 1, 0) == 1);
        CHECK(s.dew == 1);
    }
    // 분당 상한: 한 분에 1,000번 쳐도 6개
    {
        econ::State s;
        int made = 0;
        for (int i = 0; i < 1000; ++i) made += econ::on_inputs(s, 1, 10 + i * 0.01, 1, 0);
        CHECK(made == 6);
        CHECK(econ::on_inputs(s, 50, 61, 1, 0) == 1); // 다음 분엔 다시 생긴다
    }
    // 소프트캡: 하루 800개를 넘으면 100번마다
    {
        econ::State s;
        s.dayKey = 1;
        s.dayInputDew = 800;
        CHECK(econ::on_inputs(s, 99, 0, 1, 0) == 0);
        CHECK(econ::on_inputs(s, 1, 1, 1, 0) == 1);
        CHECK(econ::on_inputs(s, 50, 2, 2, 0) == 1); // 날짜가 바뀌면 초기화
    }
    // 모스링 보너스는 더한다: 3마리 = +24%
    {
        econ::State s;
        for (int i = 0; i < 100; ++i) econ::on_inputs(s, 50, i * 60.0, 1, 3);
        CHECK(s.dew == 124);
    }
    // 5분 넘게 입력이 없으면 기본 흐름도 멈춘다
    {
        econ::State s;
        econ::on_inputs(s, 1, 0, 1, 0);
        CHECK(econ::on_time(s, 90, 90, 0) == 1);
        CHECK(econ::on_time(s, 90, 400, 0) == 0);
    }
    // 클릭 보너스 쿨다운 2초
    {
        econ::State s;
        CHECK(econ::on_click_dew(s, 10));
        CHECK(!econ::on_click_dew(s, 11));
        CHECK(econ::on_click_dew(s, 12));
    }
    // 밸런스 (기획안 5.3 · 10장): 8시간 × 분당 60번, 모스링 1마리 → 800~1,000개
    {
        long long d = SimDay(8, 60, 1);
        std::printf("밸런스: 8h·분당60·1마리 = %lld개 (목표 800~1000, 기획안 계산 967)\n", d);
        CHECK(d >= 800 && d <= 1000);
        long long avg = SimDay(8, 35, 1); // WhatPulse 평균 16,836회/일 ≈ 분당 35
        std::printf("밸런스: WhatPulse 평균 = %lld개 (선행조사 708)\n", avg);
        CHECK(avg >= 656); // 첫날 구매 목표 656개
    }

    std::printf("통과 %d, 실패 %d\n", gPass, gFail);
    return gFail ? 1 : 0;
}
