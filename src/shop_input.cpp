// 상점 클릭·연속 구매 판정 (그리기는 shop.cpp). tests/test_shop.cpp 가 검사한다.
#include "art.h"
#include "shop.h"
#include "sound.h"

void shop_update_hover(ShopState& s, const Garden& g, int x, int y) {
    s.hoverItem = -1;
    s.hoverCell = -1;
    s.hoverClose = s.open && shop_layout::close_at(x, y);
    s.hoverButton = !s.open && shop_layout::button_at(x, y);
    s.seedMode = g.boughtAdopt >= econ::kMaxAdopt;
    if (s.open && x >= 0 && y >= 0) s.hoverItem = shop_layout::item_at(x, y);
    if (s.hoverItem != s.hold.item) hold_stop(s.hold); // 누른 채 다른 칸이나 띠 밖으로 나가면 멈춘다
    if (s.hoverItem != 1) s.log = DrawLog{};
    if (x < 0 || y < 0 || s.open) return;
    if (s.armedDecor >= 0) {
        int x0 = art::garden_x0();
        if (x >= x0 && x < art::W) {
            int c = (x - x0) / kCellW;
            if (c >= 0 && c < g.cells()) s.hoverCell = c;
        }
    }
}

static bool click(ShopState& s, econ::State& eco, Garden& g, int x, int y) {
    if (shop_layout::close_at(x, y)) {
        s.open = false;
        s.hoverItem = -1;
        return true;
    }
    const int item = shop_layout::item_at(x, y);
    if (item < 0) return true; // 패널 안 빈 곳 클릭은 소비
    if (item == 0) {
        if (garden_buy_expand(eco, g) == Buy::Ok) sound::play_pick();
    } else if (item == 1 && g.boughtAdopt >= econ::kMaxAdopt) {
        if (eco.dew >= gacha::kSeedBagPrice) { // 씨앗 주머니 — 뽑기는 main 이 (gacha · world)
            eco.dew -= gacha::kSeedBagPrice;
            ++s.seedBags;
            sound::play_pick();
        }
    } else if (item == 1) {
        if (garden_buy_adopt(eco, g) == Buy::Ok) sound::play_pick();
    } else {
        const int kind = item - 2;
        if (g.has_decor(kind)) {
            // 이미 가진 장식: 놓여 있으면 집어서, 아니면 그대로 배치 대기
            for (int c = 0; c < g.cells(); ++c)
                if (g.placed[c] == kind) { garden_pickup(g, c); break; }
            if (garden_free_cell(g) < 0) return true;
            s.armedDecor = kind;
            s.open = false;
        } else if (garden_buy_decor(eco, g, kind) == Buy::Ok) {
            s.armedDecor = kind;
            s.open = false;
            sound::play_pick();
        }
    }
    return true;
}

bool shop_input(ShopState& s, econ::State& eco, Garden& g, int x, int y, bool pressed, bool down, double now) {
    if (!s.open) return false;
    const int item = shop_layout::item_at(x, y);
    if (pressed) {
        s.log = DrawLog{};
        hold_stop(s.hold);
    } else if (!down) {
        hold_stop(s.hold);
        return false;
    } else if (item != s.hold.item || !hold_due(s.hold, now)) return false;

    const int64_t before = eco.dew;
    const bool seeds = g.boughtAdopt >= econ::kMaxAdopt;
    const bool consumed = click(s, eco, g, x, y);
    if (consumed) s.unsaved = true;
    const bool bought = eco.dew != before;
    // 장식은 하나씩만. 마지막 입양 뒤에는 멈춘다 — 이어서 누르고 있다가 씨앗 주머니까지 사지 않게
    const bool more = bought && s.open && item <= 1 && seeds == (g.boughtAdopt >= econ::kMaxAdopt);
    if (!more) hold_stop(s.hold);
    else if (pressed) hold_begin(s.hold, item, now);
    return consumed;
}

void shop_note_draw(ShopState& s, const gacha::Result& r) {
    const int tier = gacha::tier_of(r.species);
    if (s.log.count == 0 || tier >= gacha::tier_of(s.log.best.species)) s.log.best = r;
    ++s.log.count;
    ++s.log.tiers[tier];
}
