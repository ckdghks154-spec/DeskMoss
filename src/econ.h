#pragma once
#include <cmath>

namespace DeskMoss {

struct EconomyConfig {
    static constexpr int MAX_GARDEN_EXPANSIONS = 16;
    static constexpr int INITIAL_GARDEN_WIDTH = 64;
    static constexpr int EXPANSION_STEP = 16;
    static constexpr int MAX_MOSSLINGS = 12;

    static constexpr int DEW_PER_INPUTS_THRESHOLD = 20;
    static constexpr int MAX_DEW_PER_MINUTE_INPUT = 30;
    static constexpr int IDLE_DEW_INTERVAL_SECONDS = 30;
    static constexpr int IDLE_TIMEOUT_MINUTES = 5;

    static constexpr int PRICES_DECOR[] = { 30, 40, 80, 120, 160, 220, 300, 450 };
};

class Economy {
public:
    static int GetGardenExpansionPrice(int currentPurchasedCount) {
        if (currentPurchasedCount >= EconomyConfig::MAX_GARDEN_EXPANSIONS) return 999999;
        return static_cast<int>(std::floor(25.0 * std::pow(1.35, currentPurchasedCount)));
    }

    static int GetMosslingAdoptPrice(int currentMosslingsCount) {
        if (currentMosslingsCount >= EconomyConfig::MAX_MOSSLINGS) return 999999;
        return static_cast<int>(std::floor(60.0 * std::pow(1.55, currentMosslingsCount)));
    }

    static double GetDewMultiplier(int mosslingCount) {
        // Each mossling gives +8% (additive)
        return 1.0 + (static_cast<double>(mosslingCount) * 0.08);
    }
};

} // namespace DeskMoss
