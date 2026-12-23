#include "garden.h"

void garden_init(Garden& g) {
    g.boughtExpand = 0;
    g.boughtAdopt = 0;
    g.owned = 0;
    g.lanternLit = true;
    for (int8_t& c : g.placed) c = -1;
}

int garden_decor_at(const Garden& g, int cell) {
    if (cell < 0 || cell >= g.cells()) return -1;
    return g.placed[cell];
}

int garden_free_cell(const Garden& g) {
    for (int c = 0; c < g.cells(); ++c)
        if (g.placed[c] < 0) return c;
    return -1;
}

bool garden_can_place(const Garden& g, int decor, int cell) {
    if (!g.has_decor(decor)) return false;
    if (cell < 0 || cell >= g.cells()) return false;
    if (g.placed[cell] >= 0) return false;
    return !g.is_placed(decor);
}

bool garden_place(Garden& g, int decor, int cell) {
    if (!garden_can_place(g, decor, cell)) return false;
    g.placed[cell] = static_cast<int8_t>(decor);
    return true;
}

int garden_pickup(Garden& g, int cell) {
    if (cell < 0 || cell >= g.cells()) return -1;
    int d = g.placed[cell];
    if (d < 0) return -1;
    g.placed[cell] = -1;
    return d;
}

int garden_placed_count(const Garden& g) {
    int n = 0;
    for (int c = 0; c < g.cells(); ++c)
        if (g.placed[c] >= 0) ++n;
    return n;
}

namespace {
int64_t discounted(const Garden& g, int64_t price) {
    return g.is_placed(kGreenhouse) ? static_cast<int64_t>(static_cast<double>(price) * kGreenhouseDiscount) : price;
}
} // namespace

int64_t garden_price_expand(const Garden& g) { return discounted(g, econ::price_expand(g.boughtExpand)); }
int64_t garden_price_adopt(const Garden& g) { return discounted(g, econ::price_adopt(g.boughtAdopt)); }

econ::Perks garden_perks(const Garden& g, bool night, const int (*upg)[econ::kUpgCount]) {
    econ::Perks p;
    p.mushroom = g.is_placed(kMushroom);
    if (g.is_placed(kPebble)) p.clickCooldown = 1;
    if (g.is_placed(kWindmill)) p.passiveSec *= 0.85;
    if (night && g.lanternLit && g.is_placed(kLantern)) p.passiveSec /= 1.25;
    p.puddle = g.is_placed(kPuddle);
    if (g.is_placed(kFern)) p.softCapDew += 100;
    if (g.is_placed(kBench)) p.bonusPerMoss += 0.01;
    if (upg) econ::apply_upgrades(p, *upg);
    return p;
}

Buy garden_buy_expand(econ::State& s, Garden& g) {
    if (g.boughtExpand >= econ::kMaxExpand) return Buy::Maxed;
    int64_t price = garden_price_expand(g);
    if (s.dew < price) return Buy::NoDew;
    s.dew -= price;
    ++g.boughtExpand;
    // 정원은 왼쪽으로 넓어지고 칸은 왼쪽부터 센다 — 한 칸씩 밀어야 장식이 화면에서 제자리에 남는다
    static_assert(econ::kGardenStep == kCellW, "넓히기 한 번 = 한 칸");
    for (int c = g.cells() - 1; c > 0; --c) g.placed[c] = g.placed[c - 1];
    g.placed[0] = -1;
    return Buy::Ok;
}

Buy garden_buy_adopt(econ::State& s, Garden& g) {
    if (g.boughtAdopt >= econ::kMaxAdopt) return Buy::Maxed;
    int64_t price = garden_price_adopt(g);
    if (s.dew < price) return Buy::NoDew;
    s.dew -= price;
    ++g.boughtAdopt;
    return Buy::Ok;
}

Buy garden_buy_decor(econ::State& s, Garden& g, int kind) {
    if (kind < 0 || kind >= econ::kDecorCount) return Buy::BadKind;
    if (g.has_decor(kind)) return Buy::Owned;
    if (garden_free_cell(g) < 0) return Buy::NoSpace;
    int64_t price = econ::price_decor(kind);
    if (s.dew < price) return Buy::NoDew;
    s.dew -= price;
    g.owned = static_cast<uint8_t>(g.owned | (1u << kind));
    return Buy::Ok;
}
