#pragma once
// 꾹 눌러 연속 구매의 시간 계산. 순수 로직 — tests/test_shop.cpp 가 검사한다.
#include <algorithm>
#include <cmath>

struct ShopHold {
    int item = -1;     // 누르고 있는 품목 (-1 없음)
    int repeats = 0;   // 첫 클릭 뒤로 더 산 횟수
    double nextAt = 0; // 다음에 살 시각 (초)
};

constexpr double kHoldDelay = 0.45;    // s — 한 번만 사려던 클릭이 두 번 사지지 않게
constexpr double kHoldSlow = 0.18;     // s — 처음 간격
constexpr double kHoldFast = 0.06;     // s — 가장 빠른 간격
constexpr double kHoldSpeedUp = 0.92;  // 살 때마다 간격이 이만큼 줄어든다

inline void hold_begin(ShopHold& h, int item, double now) { h = ShopHold{item, 0, now + kHoldDelay}; }
inline void hold_stop(ShopHold& h) { h = ShopHold{}; }

// 지금 한 번 더 살 차례면 true. 한 프레임에 최대 한 번 — 화면이 멈췄다 돌아와도 몰아서 사지 않는다
inline bool hold_due(ShopHold& h, double now) {
    if (h.item < 0 || now < h.nextAt) return false;
    h.nextAt = now + std::max(kHoldFast, kHoldSlow * std::pow(kHoldSpeedUp, h.repeats));
    ++h.repeats;
    return true;
}
