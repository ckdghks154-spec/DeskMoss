#include "decor_fx.h"

#include "art.h"

int decor_at(const Garden& g, int x, int y) {
    const int x0 = art::garden_x0();
    if (x < x0 || y < 0) return -1;
    const int cell = (x - x0) / kCellW;
    if (cell >= g.cells()) return -1;
    if (y > art::surface_y(x0 + cell * kCellW + kCellW / 2)) return -1; // 땅을 누른 건 장식 클릭이 아님
    return garden_decor_at(g, cell);
}

bool decor_click(int kind, econ::State& eco, Garden& g, World& w, DecorFx& fx, double now,
                 const econ::Perks& p) {
    if (kind < 0 || kind >= econ::kDecorCount) return false;
    fx.anim[kind] = kDecorAnimTicks;
    switch (kind) {
    case kMushroom:
        if (!econ::on_click_mushroom(eco, now, p)) return false;
        world_add_drops(w, 1); // 포자 대신 이슬 한 방울이 떨어진다
        return true;
    case kLantern:
        g.lanternLit = !g.lanternLit;
        return true;
    case kPuddle: {
        const int n = econ::collect_puddle(eco);
        if (n <= 0) return false;
        world_add_drops(w, n < kMaxDewsOnScreen ? n : kMaxDewsOnScreen); // 숫자는 이미 더함
        return true;
    }
    case kBench:
        for (int c = 0; c < g.cells(); ++c)
            if (garden_decor_at(g, c) == kBench) world_add_heart(w, art::garden_x0() + c * kCellW + 4);
        return true;
    default:
        return false; // 흔들림만
    }
}

void decor_fx_tick(DecorFx& fx) {
    for (int& a : fx.anim)
        if (a > 0) --a;
}

int decor_fx_lift(const DecorFx& fx, int kind) {
    static constexpr int kBounce[kDecorAnimTicks] = {0, 1, 2, 3, 2, 1}; // 남은 틱 → 높이
    if (kind < 0 || kind >= econ::kDecorCount || kind == kPebble) return 0;
    const int a = fx.anim[kind];
    return a > 0 ? kBounce[a - 1] : 0;
}

int decor_fx_dx(const DecorFx& fx, int kind) {
    if (kind != kPebble) return 0;
    const int a = fx.anim[kind];
    return a > 0 ? ((a & 1) ? 1 : -1) * (a > 3 ? 2 : 1) : 0; // 좌우로 데굴
}
