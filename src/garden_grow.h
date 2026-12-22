#pragma once
// 넓히기 성장 애니메이션 — 순수 정수 로직 (8Hz 틱, raylib 없음).

constexpr int kGrowSweep = 8; // 성장 파동이 새 범위를 건너가는 틱
constexpr int kGrowRise = 5;  // 한 열이 제 높이로 오르는 틱
constexpr int kGrowHop = 3;   // 다 자란 소품이 튀어오르는 틱
constexpr int kGrowTicks = kGrowSweep + kGrowRise + kGrowHop;

// lo(새 왼쪽 끝)일수록 늦게, hi(기존 이음매)는 바로 시작
inline int grow_delay(int x, int lo, int hi) {
    if (hi <= lo) return 0;
    if (x >= hi) return 0;
    if (x <= lo) return kGrowSweep;
    return (hi - x) * kGrowSweep / (hi - lo);
}

// 목표 윗면보다 아직 아래(양수) 또는 위(음수)로 남은 픽셀. ease-out
inline int grow_offset(int t, int delay, int drop) {
    if (t <= delay) return drop;
    if (t >= delay + kGrowRise) return 0;
    int rem = delay + kGrowRise - t;
    int a = drop < 0 ? -drop : drop;
    int den = kGrowRise * kGrowRise;
    int mag = (a * rem * rem + den - 1) / den; // 0 보다 크면 끝까지 남긴다
    return drop < 0 ? -mag : mag;
}

// -1 이면 아직 숨김(열이 다 자라기 전), 이후 2·3·1 들썩임 다음 0
inline int grow_hop(int t, int delay) {
    int dt = t - (delay + kGrowRise);
    if (dt < 0) return -1;
    if (dt == 0) return 2;
    if (dt == 1) return 3;
    if (dt == 2) return 1;
    return 0;
}
