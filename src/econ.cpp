#include "econ.h"

#include <cmath>

namespace econ {
namespace {
// 기본 방울 k개를 보너스와 함께 보유량에 더한다
void credit(State& s, int k, int mosslings, double bonusPerMoss, double mult = 1) {
    if (k <= 0) return;
    if (mosslings < 0) mosslings = 0;
    if (mosslings > kMaxMosslings) mosslings = kMaxMosslings;
    s.frac += k * (1.0 + bonusPerMoss * mosslings) * mult;
    int64_t whole = static_cast<int64_t>(std::floor(s.frac + 1e-9));
    s.frac -= static_cast<double>(whole);
    s.dew += whole;
    s.totalDew += whole;
}
} // namespace

int64_t price_expand(int n) { return static_cast<int64_t>(std::floor(12.0 * std::pow(1.38, n) + 1e-9)); }
int64_t price_adopt(int n) { return static_cast<int64_t>(std::floor(30.0 * std::pow(1.52, n) + 1e-9)); }
int64_t price_upgrade(int kind, int level) {
    static constexpr double kBase[kUpgCount] = {40, 80, 120, 200, 150};
    static constexpr double kMul[kUpgCount] = {1.55, 1.75, 1.7, 1.85, 1.7};
    if (kind < 0 || kind >= kUpgCount || level < 0 || level >= kUpgMax[kind]) return -1;
    return static_cast<int64_t>(std::floor(kBase[kind] * std::pow(kMul[kind], level) + 1e-9));
}

void apply_upgrades(Perks& p, const int (&upg)[kUpgCount]) {
    auto lv = [&](int k) { return upg[k] < 0 ? 0 : (upg[k] > kUpgMax[k] ? kUpgMax[k] : upg[k]); };
    p.inputMult *= 1.0 + 0.10 * lv(kUpgHands);
    p.passiveSec *= (kPassiveSec - 6.0 * lv(kUpgBreeze)) / kPassiveSec;
    p.puddleMax += 10 * lv(kUpgPuddle);
    p.puddleSec -= 30.0 * lv(kUpgPuddle);
    p.softCapDew += 100 * lv(kUpgBowl);
    p.bonusPerMoss += 0.01 * lv(kUpgFriends);
}

UpgBuy buy_upgrade(State& s, int kind) {
    if (kind < 0 || kind >= kUpgCount) return UpgBuy::BadKind;
    const int64_t price = price_upgrade(kind, s.upg[kind]);
    if (price < 0) return UpgBuy::Maxed;
    if (s.dew < price) return UpgBuy::NoDew;
    s.dew -= price;
    ++s.upg[kind];
    return UpgBuy::Ok;
}
int64_t price_decor(int kind) {
    static constexpr int64_t kPrices[kDecorCount] = {30, 80, 180, 350, 600, 900, 1300, 1800};
    return (kind >= 0 && kind < kDecorCount) ? kPrices[kind] : -1;
}

int on_inputs(State& s, int n, double now, int dayKey, int mosslings, const Perks& p) {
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
        int need = s.dayInputDew >= p.softCapDew ? kSoftCapInputsPerDew : kInputsPerDew;
        if (s.pending < need || s.minuteDew >= kMaxInputDewPerMin) break;
        s.pending -= need;
        ++s.minuteDew;
        ++s.dayInputDew;
        ++made;
    }
    credit(s, made, mosslings, p.bonusPerMoss, p.inputMult * p.allMult);
    return made;
}

int on_time(State& s, double dt, double now, int mosslings, const Perks& p) {
    if (now - s.lastInput > kActiveWindowSec) { // 쓰는 중이 아님 → 웅덩이에만 고인다
        if (!p.puddle || s.puddle >= p.puddleMax) return 0;
        s.puddleAcc += dt;
        while (s.puddleAcc >= p.puddleSec && s.puddle < p.puddleMax) {
            s.puddleAcc -= p.puddleSec;
            ++s.puddle;
        }
        return 0;
    }
    s.passiveAcc += dt;
    int made = 0;
    while (s.passiveAcc >= p.passiveSec) {
        s.passiveAcc -= p.passiveSec;
        ++made;
    }
    credit(s, made, mosslings, p.bonusPerMoss, p.allMult);
    return made;
}

bool on_click_dew(State& s, double now, const Perks& p) {
    if (now - s.lastClickBonus < p.clickCooldown) return false;
    s.lastClickBonus = now;
    ++s.dew;
    ++s.totalDew;
    return true;
}
bool on_click_mushroom(State& s, double now, const Perks& p) {
    if (!p.mushroom || now - s.lastMushroom < kMushroomCooldown) return false;
    s.lastMushroom = now;
    s.dew += kMushroomDew;
    s.totalDew += kMushroomDew;
    return true;
}

int collect_puddle(State& s) {
    const int n = s.puddle;
    s.puddle = 0;
    s.puddleAcc = 0;
    s.dew += n;
    s.totalDew += n;
    return n;
}
} // namespace econ
