#include "achievements.h"

namespace {

const char* const kAchIds[ACH_COUNT] = {
    "ACH_FIRST_DEW",
    "ACH_DEW_1K",
    "ACH_DEW_10K",
    "ACH_GARDEN_HALF",
    "ACH_GARDEN_FULL",
    "ACH_FIRST_FRIEND",
    "ACH_FULL_FAMILY",
    "ACH_DECORATOR",
    "ACH_NIGHT_OWL",
    "ACH_PETTER"
};

uint32_t bit(int a) {
    return uint32_t{1} << a;
}

}  // namespace

const char* ach_id(int a) {
    if (a < 0 || a >= ACH_COUNT) return "";
    return kAchIds[a];
}

uint32_t ach_check(const econ::State& eco, const Garden& g) {
    using namespace econ;
    constexpr uint32_t kDecorMask = (uint32_t{1} << kDecorCount) - 1u;
    uint32_t earned = 0;

    if (eco.totalDew >= 1) earned |= bit(ACH_FIRST_DEW);
    if (eco.totalDew >= 1000) earned |= bit(ACH_DEW_1K);
    if (eco.totalDew >= 10000) earned |= bit(ACH_DEW_10K);
    if (g.boughtExpand >= 8) earned |= bit(ACH_GARDEN_HALF);
    if (g.boughtExpand >= kMaxExpand) earned |= bit(ACH_GARDEN_FULL);
    if (g.boughtAdopt >= 1) earned |= bit(ACH_FIRST_FRIEND);
    if (g.boughtAdopt >= kMaxAdopt) earned |= bit(ACH_FULL_FAMILY);
    if ((static_cast<uint32_t>(g.owned) & kDecorMask) == kDecorMask) earned |= bit(ACH_DECORATOR);
    if (eco.nightSec >= static_cast<double>(kNightOwlSec)) earned |= bit(ACH_NIGHT_OWL);
    if (eco.pets >= kPetterCount) earned |= bit(ACH_PETTER);

    return earned & ~eco.achDone;
}

void ach_on_time(econ::State& eco, double dt, bool night, const Garden& g) {
    if (!night || !(dt > 0.0) || !g.lanternLit || !g.is_placed(kLanternKind)) return;
    eco.nightSec += dt;
    const double limit = static_cast<double>(kNightOwlSec);
    if (eco.nightSec > limit) eco.nightSec = limit;
}
