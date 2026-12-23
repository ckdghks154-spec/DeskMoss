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
    // 가격 공식 n = 0, 1, 15 (2026-12 경제 개편: 초반을 싸게, 뒤로 갈수록 가파르게)
    CHECK(econ::price_expand(0) == 12);
    CHECK(econ::price_expand(1) == 16);    // 16.56
    CHECK(econ::price_expand(15) == 1504); // 12 × 1.38^15 = 1504.6…
    CHECK(econ::price_adopt(0) == 30);
    CHECK(econ::price_adopt(1) == 45);     // 45.6
    CHECK(econ::price_adopt(10) == 1974);  // 30 × 1.52^10 = 1974.4… (11번째 입양이 마지막)
    CHECK(econ::kStartDew >= econ::price_expand(0)); // 새로 시작하면 바로 하나 살 수 있다

    // 성장 업그레이드: 단계마다 비싸지고, 최대면 -1
    for (int k = 0; k < econ::kUpgCount; ++k) {
        for (int l = 1; l < econ::kUpgMax[k]; ++l) CHECK(econ::price_upgrade(k, l) > econ::price_upgrade(k, l - 1));
        CHECK(econ::price_upgrade(k, econ::kUpgMax[k]) == -1);
    }
    CHECK(econ::price_upgrade(-1, 0) == -1 && econ::price_upgrade(econ::kUpgCount, 0) == -1);
    {
        econ::State s;
        s.dew = econ::price_upgrade(econ::kUpgHands, 0) - 1;
        CHECK(econ::buy_upgrade(s, econ::kUpgHands) == econ::UpgBuy::NoDew && s.upg[econ::kUpgHands] == 0);
        s.dew += 1;
        CHECK(econ::buy_upgrade(s, econ::kUpgHands) == econ::UpgBuy::Ok && s.dew == 0 && s.upg[econ::kUpgHands] == 1);
        s.upg[econ::kUpgBreeze] = econ::kUpgMax[econ::kUpgBreeze];
        s.dew = 1000000;
        CHECK(econ::buy_upgrade(s, econ::kUpgBreeze) == econ::UpgBuy::Maxed && s.dew == 1000000);
        CHECK(econ::buy_upgrade(s, 9) == econ::UpgBuy::BadKind);
    }
    // 업그레이드 효과: 부지런한 손 10단계 = 입력 이슬 ×2, 산들바람 5단계 = 30초, 웅덩이·그릇·이웃
    {
        int upg[econ::kUpgCount] = {10, 5, 5, 5, 5};
        econ::Perks p;
        econ::apply_upgrades(p, upg);
        CHECK(p.inputMult > 1.999 && p.inputMult < 2.001);
        CHECK(p.passiveSec > 29.999 && p.passiveSec < 30.001);
        CHECK(p.puddleMax == econ::kPuddleMaxAll && p.puddleSec == econ::kPuddleSec - 150);
        CHECK(p.softCapDew == econ::kSoftCapDew + 500);
        CHECK(p.bonusPerMoss > econ::kBonusPerMossling + 0.0499 && p.bonusPerMoss < econ::kBonusPerMossling + 0.0501);
        econ::State a, b;
        econ::Perks none;
        for (int i = 0; i < 10; ++i) {
            econ::on_inputs(a, 40, i * 60.0, 1, 0, none);
            econ::on_inputs(b, 40, i * 60.0, 1, 0, p);
        }
        CHECK(a.dew == 10 && b.dew == 20); // 입력 이슬만 두 배
    }

    // 40번에 1개
    {
        econ::State s;
        CHECK(econ::on_inputs(s, 39, 0, 1, 0) == 0);
        CHECK(econ::on_inputs(s, 1, 1, 1, 0) == 1);
        CHECK(s.dew == 1);
    }
    // 분당 상한: 한 분에 1,000번 쳐도 8개
    {
        econ::State s;
        int made = 0;
        for (int i = 0; i < 1000; ++i) made += econ::on_inputs(s, 1, 10 + i * 0.01, 1, 0);
        CHECK(made == econ::kMaxInputDewPerMin);
        CHECK(econ::on_inputs(s, 40, 61, 1, 0) == 1); // 다음 분엔 다시 생긴다
    }
    // 소프트캡: 하루 800개를 넘으면 80번마다
    {
        econ::State s;
        s.dayKey = 1;
        s.dayInputDew = 800;
        CHECK(econ::on_inputs(s, 79, 0, 1, 0) == 0);
        CHECK(econ::on_inputs(s, 1, 1, 1, 0) == 1);
        CHECK(econ::on_inputs(s, 40, 2, 2, 0) == 1); // 날짜가 바뀌면 초기화
    }
    // 모스링 보너스는 더한다: 3마리 = +24%
    {
        econ::State s;
        for (int i = 0; i < 100; ++i) econ::on_inputs(s, 40, i * 60.0, 1, 3);
        CHECK(s.dew == 124);
    }
    // 5분 넘게 입력이 없으면 기본 흐름도 멈춘다
    {
        econ::State s;
        econ::on_inputs(s, 1, 0, 1, 0);
        CHECK(econ::on_time(s, 60, 60, 0) == 1);
        CHECK(econ::on_time(s, 60, 400, 0) == 0);
    }
    // 클릭 보너스 쿨다운 2초
    {
        econ::State s;
        CHECK(econ::on_click_dew(s, 10));
        CHECK(!econ::on_click_dew(s, 11));
        CHECK(econ::on_click_dew(s, 12));
    }
    // 밸런스 (경제 개편 docs/design/economy-v2.md): 8시간 × 분당 60번, 모스링 1마리 → 1,200~1,400개
    {
        long long d = SimDay(8, 60, 1);
        std::printf("밸런스: 8h·분당60·1마리 = %lld개 (목표 1200~1400)\n", d);
        CHECK(d >= 1200 && d <= 1400);
        long long avg = SimDay(8, 35, 1); // WhatPulse 평균 16,836회/일 ≈ 분당 35
        std::printf("밸런스: WhatPulse 평균 = %lld개 (목표 900 이상)\n", avg);
        CHECK(avg >= 900);
    }

    std::printf("통과 %d, 실패 %d\n", gPass, gFail);
    return gFail ? 1 : 0;
}
