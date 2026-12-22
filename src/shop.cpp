#include "shop.h"

#include <cstdio>

#include <algorithm>
#include <vector>

#include "art.h"
#include "gacha.h"
#include "raylib.h"
#include "sound.h"
#include "strings.h"

static_assert(shop_layout::kItems == str::kItemCount, "상점 품목 수와 이름 표 수가 같아야 한다");
static_assert(art::ICON_EXPAND == 0 && art::ICON_ADOPT == 1 && art::ICON_MUSH == 2 && art::ICON_GREENHOUSE == 9 &&
                  art::ICON_SHOP == 10,
              "상점 아이콘 순서 = 품목 순서 (넓히기·입양·장식 8종)");

namespace {
bool gKo = true;
bool gFontTried = false;
Font gFont{};

struct ItemInfo {
    long long price = 0;
    bool available = false; // 지금 살 수 있거나(배치 가능) 옮길 수 있다
    bool badge = false;     // 최대·보유 표시(체크)를 붙인다
};

ItemInfo item_info(int i, const econ::State& eco, const Garden& g) {
    ItemInfo inf;
    if (i == 0) {
        inf.price = static_cast<long long>(garden_price_expand(g));
        inf.badge = g.boughtExpand >= econ::kMaxExpand;
        inf.available = !inf.badge && eco.dew >= inf.price;
    } else if (i == 1 && g.boughtAdopt >= econ::kMaxAdopt) { // 씨앗 주머니
        inf.price = gacha::kSeedBagPrice;
        inf.available = eco.dew >= inf.price;
    } else if (i == 1) {
        inf.price = static_cast<long long>(garden_price_adopt(g));
        inf.badge = g.boughtAdopt >= econ::kMaxAdopt;
        inf.available = !inf.badge && eco.dew >= inf.price;
    } else {
        int k = i - 2;
        inf.price = static_cast<long long>(econ::price_decor(k));
        inf.badge = g.has_decor(k);
        if (inf.badge) inf.available = g.is_placed(k) || garden_free_cell(g) >= 0; // 집어 옮기거나 놓기
        else inf.available = garden_free_cell(g) >= 0 && eco.dew >= inf.price;
    }
    return inf;
}

void ensure_font() {
    if (gFontTried) return;
    gFontTried = true;
    // 품목 이름에 쓰이는 글자 코드포인트만 모아 온다 (한글 전체를 불러오면 메모리를 많이 쓴다)
    std::vector<int> cps;
    std::vector<const char*> texts = {" · ", str::seed_name(gKo), str::seed_desc(gKo)};
    for (int i = 0; i < str::kItemCount; ++i) {
        texts.push_back(str::item(i, gKo));
        texts.push_back(str::desc(i, gKo));
    }
    for (const char* text : texts) { // 툴팁에 쓰는 글자만
        const unsigned char* p = reinterpret_cast<const unsigned char*>(text);
        while (*p) {
            int cp, n;
            if (*p < 0x80) { cp = *p; n = 1; }
            else if ((*p & 0xE0) == 0xC0) { cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F); n = 2; }
            else if ((*p & 0xF0) == 0xE0) { cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); n = 3; }
            else { cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); n = 4; }
            if (std::find(cps.begin(), cps.end(), cp) == cps.end()) cps.push_back(cp);
            p += n;
        }
    }
    if (cps.empty()) return;
    // 한글은 raylib 기본 글꼴에 없다 → Windows 기본 한글 글꼴에서 필요한 글자만 (기획안 6장)
    const char* path = gKo ? "C:/Windows/Fonts/malgun.ttf" : "C:/Windows/Fonts/segoeui.ttf";
    gFont = LoadFontEx(path, 32, cps.data(), static_cast<int>(cps.size()));
    if (gFont.texture.id == 0) gFont = Font{};
}
} // namespace

void shop_init(ShopState& s, bool korean) {
    s = ShopState{};
    gKo = korean;
}

void shop_shutdown() {
    if (gFont.texture.id != 0) UnloadFont(gFont);
    gFont = Font{};
    gFontTried = false;
}

void shop_draw_button() {
    art::draw_panel(302, 1, 18, 16);
    art::draw_icon(art::ICON_SHOP, 311, 9);
}

void shop_draw(const ShopState& s, const econ::State& eco, const Garden& g) {
    art::draw_panel(0, 0, art::W, art::H);
    for (int i = 0; i < shop_layout::kItems; ++i) {
        const int x = shop_layout::kX0 + i * shop_layout::kCellW;
        const int cx = x + 15;
        const ItemInfo inf = item_info(i, eco, g);
        if (s.hoverItem == i) art::draw_highlight(x, shop_layout::kCellY, shop_layout::kCellW - 1, shop_layout::kCellH, inf.available);
        art::draw_icon(static_cast<art::Icon>(i), cx, 15); // ICON_EXPAND=0 … ICON_GREENHOUSE=9 = 품목 순서
        if (inf.badge) art::draw_icon(art::ICON_CHECK, x + 25, 8);
        // 다 샀거나(넓히기·입양 상한) 이미 가진 장식은 가격 대신 MAX
        if (inf.badge) {
            art::draw_max(cx - 5, 36);
            continue;
        }
        // 가격: 3×5 숫자, 칸 가운데 정렬 (자리수 × 4 - 1)
        int len = 1;
        for (long long p = inf.price; p >= 10; p /= 10) ++len;
        art::draw_number(inf.price, cx - (len * 4 - 1) / 2, 36);
    }
    art::draw_icon(art::ICON_CLOSE, 311, 11);
}

void shop_draw_placement(const ShopState& s, const Garden& g, int tick) {
    if (s.armedDecor < 0 || s.hoverCell < 0) return;
    const int cellX = art::garden_x0() + s.hoverCell * kCellW;
    art::draw_placement_cursor(cellX, tick, garden_can_place(g, s.armedDecor, s.hoverCell));
}

void shop_draw_tooltip(const ShopState& s, int scale, int winW, int winH) {
    if (!s.open || s.hoverItem < 0) return;
    ensure_font();
    if (gFont.texture.id == 0) return; // 글꼴이 없으면 툴팁만 생략 (아이콘·가격은 그대로)
    char name[256];
    const bool seed = s.hoverItem == 1 && s.seedMode;
    std::snprintf(name, sizeof name, "%s · %s", seed ? str::seed_name(gKo) : str::item(s.hoverItem, gKo),
                  seed ? str::seed_desc(gKo) : str::desc(s.hoverItem, gKo));
    const float fs = static_cast<float>(9 * scale);
    const Vector2 tw = MeasureTextEx(gFont, name, fs, 1.0f);
    const float x = (static_cast<float>(winW) - tw.x) * 0.5f;
    const float pad = static_cast<float>(2 * scale);
    const float y = static_cast<float>(winH) - tw.y - pad * 2 - static_cast<float>(scale);
    DrawRectangle(static_cast<int>(x - pad * 2), static_cast<int>(y - pad), static_cast<int>(tw.x + pad * 4),
                  static_cast<int>(tw.y + pad * 2), Color{20, 28, 24, 236});
    DrawRectangleLines(static_cast<int>(x - pad * 2), static_cast<int>(y - pad), static_cast<int>(tw.x + pad * 4),
                       static_cast<int>(tw.y + pad * 2), Color{111, 154, 120, 255});
    DrawTextEx(gFont, name, Vector2{x, y}, fs, 1.0f, Color{255, 253, 242, 255});
}

void shop_update_hover(ShopState& s, const Garden& g, int x, int y) {
    s.hoverItem = -1;
    s.hoverCell = -1;
    s.seedMode = g.boughtAdopt >= econ::kMaxAdopt;
    if (x < 0 || y < 0) return;
    if (s.open) {
        s.hoverItem = shop_layout::item_at(x, y);
        return;
    }
    if (s.armedDecor >= 0) {
        int x0 = art::garden_x0();
        if (x >= x0 && x < art::W) {
            int c = (x - x0) / kCellW;
            if (c >= 0 && c < g.cells()) s.hoverCell = c;
        }
    }
}

bool shop_click(ShopState& s, econ::State& eco, Garden& g, int x, int y) {
    if (!s.open) return false;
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
