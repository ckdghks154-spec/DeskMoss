// 상점 클릭·연속 구매 판정 (그리기는 shop.cpp). tests/test_shop.cpp 가 검사한다.
#include "art.h"
#include "shop.h"
#include "sound.h"

using namespace shop_layout;

void shop_update_hover(ShopState& s, const Garden& g, int x, int y) {
    s.hoverItem = -1;
    s.hoverTab = -1;
    s.hoverCell = -1;
    s.hoverClose = s.open && close_at(x, y);
    s.hoverButton = !s.open && button_at(x, y);
    s.seedMode = g.boughtAdopt >= econ::kMaxAdopt;
    if (s.open && x >= 0 && y >= 0) {
        s.hoverItem = item_at(x, y);
        if (s.hoverItem >= kTabItems[s.tab]) s.hoverItem = -1; // 이 탭에 없는 칸
        s.hoverTab = tab_at(x, y);
    }
    if (s.hoverItem != s.hold.item) hold_stop(s.hold); // 누른 채 다른 칸이나 띠 밖으로 나가면 멈춘다
    if (s.tab != kTabGarden || s.hoverItem != 1) s.log = DrawLog{};
    if (x < 0 || y < 0 || s.open) return;
    if (s.armedDecor >= 0) {
        int x0 = art::garden_x0();
        if (x >= x0 && x < art::W) {
            int c = (x - x0) / kCellW;
            if (c >= 0 && c < g.cells()) s.hoverCell = c;
        }
    }
}

bool shop_has_deal(const econ::State& eco, const Garden& g) {
    if (g.boughtExpand < econ::kMaxExpand && eco.dew >= garden_price_expand(g)) return true;
    if (g.boughtAdopt < econ::kMaxAdopt && eco.dew >= garden_price_adopt(g)) return true;
    if (garden_free_cell(g) >= 0)
        for (int k = 0; k < econ::kDecorCount; ++k)
            if (!g.has_decor(k) && eco.dew >= econ::price_decor(k)) return true;
    for (int i = 0; i < econ::kUpgCount; ++i) {
        const int64_t p = econ::price_upgrade(i, eco.upg[i]);
        if (p >= 0 && eco.dew >= p) return true;
    }
    const Kit none;
    for (int i : {dust::kBlessing, dust::kLuck}) { // 별가루로 사는 영구 효과
        const int64_t p = dust::price(i, eco, none);
        if (p >= 0 && eco.stardust >= p) return true;
    }
    return false; // 씨앗·꾸미기는 끝없이 살 수 있어 불빛을 켜지 않는다 (늘 켜져 있으면 의미가 없다)
}

static void click_garden(ShopState& s, econ::State& eco, Garden& g, int item) {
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
            if (garden_free_cell(g) < 0) return;
            s.armedDecor = kind;
            s.open = false;
        } else if (garden_buy_decor(eco, g, kind) == Buy::Ok) {
            s.armedDecor = kind;
            s.open = false;
            sound::play_pick();
        }
    }
}

static bool click(ShopState& s, econ::State& eco, Garden& g, Kit& kit, int x, int y) {
    if (close_at(x, y)) {
        s.open = false;
        s.hoverItem = -1;
        return true;
    }
    const int tab = tab_at(x, y);
    if (tab >= 0) {
        if (tab != s.tab) sound::play_pick();
        s.tab = tab;
        s.log = DrawLog{};
        return true;
    }
    const int item = item_at(x, y);
    if (item < 0 || item >= kTabItems[s.tab]) return true; // 패널 안 빈 곳 클릭은 소비
    switch (s.tab) {
    case kTabGarden: click_garden(s, eco, g, item); break;
    case kTabGrow:
        if (econ::buy_upgrade(eco, item) == econ::UpgBuy::Ok) sound::play_pick();
        break;
    case kTabTheme:
        if (kit_theme_owned(kit, item)) kit.theme = item;
        else if (kit_buy_theme(kit, eco.dew, item) == KitBuy::Ok) sound::play_pick();
        break;
    case kTabAcc:
        if (kit_acc_owned(kit, item)) kit.accessory = kit.accessory == item ? kAccNone : item; // 쓰던 것을 누르면 벗는다
        else if (kit_buy_acc(kit, eco.dew, item) == KitBuy::Ok) sound::play_pick();
        break;
    case kTabStar: {
        const dust::Buy r = dust::buy(item, eco, kit, s.dustSeeds);
        if (r == dust::Buy::Ok || r == dust::Buy::Toggled) sound::play_pick();
        break;
    }
    default: break;
    }
    return true;
}

bool shop_input(ShopState& s, econ::State& eco, Garden& g, Kit& kit, int x, int y, bool pressed, bool down, double now) {
    if (!s.open) return false;
    const int item = item_at(x, y);
    if (pressed) {
        s.log = DrawLog{};
        hold_stop(s.hold);
    } else if (!down) {
        hold_stop(s.hold);
        return false;
    } else if (item != s.hold.item || !hold_due(s.hold, now)) return false;

    const int64_t before = eco.dew + eco.stardust;
    const bool seeds = g.boughtAdopt >= econ::kMaxAdopt;
    const int tab = s.tab;
    const bool consumed = click(s, eco, g, kit, x, y);
    if (consumed) s.unsaved = true;
    const bool bought = eco.dew + eco.stardust != before;
    // 꾹 누르기: 넓히기·입양(·씨앗 주머니)·업그레이드·별가루 씨앗과 축복만. 장식·꾸미기는 하나씩.
    // 마지막 입양 뒤에는 멈춘다 — 이어서 누르고 있다가 씨앗 주머니까지 사지 않게
    const bool repeatable = (tab == kTabGarden && item <= 1 && seeds == (g.boughtAdopt >= econ::kMaxAdopt)) || tab == kTabGrow ||
                            (tab == kTabStar && item <= dust::kBlessing);
    const bool more = bought && s.open && s.tab == tab && repeatable;
    if (!more) hold_stop(s.hold);
    else if (pressed) hold_begin(s.hold, item, now);
    return consumed;
}

void shop_note_draw(ShopState& s, const gacha::Result& r) {
    const int tier = gacha::tier_of(r.species);
    if (s.log.count == 0 || tier >= gacha::tier_of(s.log.best.species)) s.log.best = r;
    ++s.log.count;
    ++s.log.tiers[tier];
    s.log.dust += r.stardust;
}
