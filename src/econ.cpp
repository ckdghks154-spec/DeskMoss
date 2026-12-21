#include "econ.h"

#include <cmath>

namespace econ {
namespace {
// 기본 방울 k개를 보너스와 함께 보유량에 더한다
void credit(State& s, int k, int mosslings) {
    if (k <= 0) return;
    if (mosslings < 0) mosslings = 0;
    if (mosslings > kMaxMosslings) mosslings = kMaxMosslings;
    s.frac += k * (1.0 + kBonusPerMossling * mosslings);
    int64_t whole = static_cast<int64_t>(std::floor(s.frac + 1e-9));
    s.frac -= static_cast<double>(whole);
    s.dew += whole;
    s.totalDew += whole;
}
} // namespace

int64_t price_expand(int n) { return static_cast<int64_t>(std::floor(25.0 * std::pow(1.35, n) + 1e-9)); }
int64_t price_adopt(int n) { return static_cast<int64_t>(std::floor(60.0 * std::pow(1.55, n) + 1e-9)); }
int64_t price_decor(int kind) {
    static constexpr int64_t kPrices[kDecorCount] = {30, 40, 80, 120, 160, 220, 300, 450};
    return (kind >= 0 && kind < kDecorCount) ? kPrices[kind] : -1;
}

int on_inputs(State& s, int n, double now, int dayKey, int mosslings) {
    if (n <= 0) return 0;
    s.lastInput = now;
    s.totalInputs += n;
    if (dayKey != s.dayKey) { s.dayKey = dayKey; s.dayInputDew = 0; }
    int minute = static_cast<int>(std::floor(now / 60.0));
    if (minute != s.minuteIndex) { s.minuteIndex = minute; s.minuteDew = 0; }

    // 분당 인정 입력 상한: 이번 분에 남은 이슬 수 × 50 번까지만 받는다. 넘는 입력은 버린다
    int roomDew = kMaxInputDewPerMin - s.minuteDew;
    if (roomDew <= 0) return 0;
    int64_t room = static_cast<int64_t>(roomDew) * kInputsPerDew - s.pending;
    if (n > room) n = static_cast<int>(room);

    int made = 0;
    s.pending += n;
    for (;;) {
        int need = s.dayInputDew >= kSoftCapDew ? kSoftCapInputsPerDew : kInputsPerDew;
        if (s.pending < need || s.minuteDew >= kMaxInputDewPerMin) break;
        s.pending -= need;
        ++s.minuteDew;
        ++s.dayInputDew;
        ++made;
    }
    credit(s, made, mosslings);
    return made;
}

int on_time(State& s, double dt, double now, int mosslings) {
    if (now - s.lastInput > kActiveWindowSec) return 0; // 쓰는 중이 아님
    s.passiveAcc += dt;
    int made = 0;
    while (s.passiveAcc >= kPassiveSec) {
        s.passiveAcc -= kPassiveSec;
        ++made;
    }
    credit(s, made, mosslings);
    return made;
}

bool on_click_dew(State& s, double now) {
    if (now - s.lastClickBonus < kClickBonusCooldown) return false;
    s.lastClickBonus = now;
    ++s.dew;
    ++s.totalDew;
    return true;
}
} // namespace econ
