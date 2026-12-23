#include "shop.h"

#include <cstdio>

#include <algorithm>
#include <vector>

#include "art.h"
#include "gacha.h"
#include "raylib.h"
#include "strings.h"

static_assert(shop_layout::kItems == str::kItemCount, "상점 품목 수와 이름 표 수가 같아야 한다");
static_assert(art::ICON_EXPAND == 0 && art::ICON_ADOPT == 1 && art::ICON_MUSH == 2 && art::ICON_GREENHOUSE == 9 &&
                  art::ICON_SHOP == 10,
              "상점 아이콘 순서 = 품목 순서 (넓히기·입양·장식 8종)");

namespace {
bool gKo = true;
int gFontSize = 0; // 불러온 글꼴 크기 (px). 배율이 바뀌면 다시 불러온다
Font gFont{};

// 뽑기 결과 글자 색: 일반 연두 · 희귀 청록 · 전설 금 · 히든 분홍 (정원에서 터지는 색과 같은 계열)
constexpr Color kTierText[4] = {{190, 232, 150, 255}, {112, 224, 214, 255}, {255, 214, 92, 255}, {255, 168, 212, 255}};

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

// 화면에 찍을 크기 그대로 굽는다 — 줄이거나 늘리면 픽셀 그림 옆에서 흐려 보인다
void ensure_font(int size) {
    if (gFontSize == size) return;
    if (gFont.texture.id != 0) UnloadFont(gFont);
    gFont = Font{};
    gFontSize = size;
    // 품목 이름에 쓰이는 글자 코드포인트만 모아 온다 (한글 전체를 불러오면 메모리를 많이 쓴다)
    std::vector<int> cps;
    std::vector<const char*> texts = {" · ", str::shop_hint(gKo), str::seed_name(gKo), str::seed_desc(gKo)};
    for (int i = 0; i < str::kItemCount; ++i) {
        texts.push_back(str::item(i, gKo));
        texts.push_back(str::desc(i, gKo));
    }
    texts.push_back(str::draw_glyphs(gKo)); // 뽑기 결과 줄: 숫자·등급·종류 이름
    for (int t = 0; t < 4; ++t) texts.push_back(str::tier(t, gKo));
    for (int sp = 0; sp < gacha::kSpecies; ++sp) texts.push_back(gacha::name(sp, gKo));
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
    gFont = LoadFontEx(path, size, cps.data(), static_cast<int>(cps.size()));
    if (gFont.texture.id == 0) gFont = Font{};
    else SetTextureFilter(gFont.texture, TEXTURE_FILTER_POINT);
}
} // namespace

void shop_init(ShopState& s, bool korean) {
    s = ShopState{};
    gKo = korean;
}

void shop_shutdown() {
    if (gFont.texture.id != 0) UnloadFont(gFont);
    gFont = Font{};
    gFontSize = 0;
}

void shop_draw_button(const ShopState& s) {
    using namespace shop_layout;
    art::draw_plate(kButtonX, kButtonY, kButtonW, kButtonH, s.hoverButton ? art::PLATE_BUTTON_HOVER : art::PLATE_BUTTON);
    art::draw_icon(art::ICON_SHOP, kButtonX + kButtonW / 2, kButtonY + kButtonH / 2);
}

// 숫자를 cx 가운데에 (3×5, 간격 4)
static void centered_number(long long n, int cx, int y, bool dim) {
    int len = 1;
    for (long long p = n; p >= 10; p /= 10) ++len;
    art::draw_number(n, cx - (len * 4 - 1) / 2, y, dim);
}

void shop_draw(const ShopState& s, const econ::State& eco, const Garden& g) {
    using namespace shop_layout;
    constexpr int kIconY = kCellY + 11, kPriceY = kCellY + 23;
    art::draw_plate(0, 0, art::W, art::H, art::PLATE_PANEL);
    // 가진 이슬 — 패널이 정원의 이슬 표시를 덮으므로 여기에 다시 보여 준다
    art::draw_plate(kWalletX, kCellY, kWalletW, kCellH, art::PLATE_BAR);
    art::draw(art::DEW, kWalletX + kWalletW / 2 - 3, kIconY - 3);
    centered_number(eco.dew, kWalletX + kWalletW / 2, kPriceY, false);
    for (int i = 0; i < kItems; ++i) {
        const int x = kX0 + i * kItemW, cx = x + (kItemW - 1) / 2;
        const ItemInfo inf = item_info(i, eco, g);
        const art::Plate plate = s.hoverItem != i ? art::PLATE_CELL : inf.available ? art::PLATE_CELL_OK : art::PLATE_CELL_NO;
        art::draw_plate(x, kCellY, kItemW - 1, kCellH, plate);
        art::draw_icon(i == 1 && s.seedMode ? art::ICON_SEED : static_cast<art::Icon>(i), cx, kIconY); // ICON_EXPAND=0 … = 품목 순서
        if (inf.badge) { // 다 샀거나(넓히기·입양 상한) 이미 가진 장식은 가격 대신 MAX
            art::draw_icon(art::ICON_CHECK, x + kItemW - 5, kCellY + 4);
            art::draw_max(cx - 5, kPriceY);
        } else centered_number(inf.price, cx, kPriceY, !inf.available);
    }
    art::draw_plate(kCloseX, kCellY, kCloseS, kCloseS, s.hoverClose ? art::PLATE_CELL_NO : art::PLATE_CELL);
    art::draw_icon(art::ICON_CLOSE, kCloseX + kCloseS / 2, kCellY + kCloseS / 2);
    art::draw_plate(kWalletX, kBarY, art::W - kWalletX * 2, kBarH, art::PLATE_BAR);
}

void shop_draw_placement(const ShopState& s, const Garden& g, int tick) {
    if (s.armedDecor < 0 || s.hoverCell < 0) return;
    const int cellX = art::garden_x0() + s.hoverCell * kCellW;
    art::draw_placement_cursor(cellX, tick, garden_can_place(g, s.armedDecor, s.hoverCell));
}

// 뽑기 결과 한 줄. 하나면 "희귀 · 이슬여우 · 새로 만남!", 여럿이면 "12번 · 일반 9 · 희귀 3 · 이슬여우"
static void draw_result_line(const DrawLog& log, char* out, size_t size) {
    const gacha::Result& r = log.best;
    const char* name = gacha::name(r.species, gKo);
    if (log.count == 1) {
        const char* tier = str::tier(gacha::tier_of(r.species), gKo);
        if (r.isNew) std::snprintf(out, size, "%s · %s · %s", tier, name, gKo ? "새로 만남!" : "New!");
        else if (r.refund) std::snprintf(out, size, gKo ? "%s · %s · 이슬 +%d" : "%s · %s · +%d dew", tier, name, r.refund);
        else std::snprintf(out, size, gKo ? "%s · %s · 별 %d개" : "%s · %s · %d stars", tier, name, r.stars);
        return;
    }
    int n = std::snprintf(out, size, gKo ? "%d번" : "%d pulls", log.count);
    for (int t = 0; t < 4; ++t)
        if (log.tiers[t]) n += std::snprintf(out + n, size - n, " · %s %d", str::tier(t, gKo), log.tiers[t]);
    std::snprintf(out + n, size - n, " · %s", name);
}

void shop_draw_text(const ShopState& s, int scale) {
    if (!s.open) return;
    const int size = 9 * scale;
    ensure_font(size);
    if (gFont.texture.id == 0) return; // 글꼴이 없으면 설명만 생략 (아이콘·가격은 그대로)
    const int i = s.hoverItem;
    const bool seed = i == 1 && s.seedMode;
    const bool result = i == 1 && s.log.count > 0;
    char line[256];
    if (result) draw_result_line(s.log, line, sizeof line);
    else if (i < 0) std::snprintf(line, sizeof line, "%s", str::shop_hint(gKo));
    else std::snprintf(line, sizeof line, "%s · %s", seed ? str::seed_name(gKo) : str::item(i, gKo), seed ? str::seed_desc(gKo) : str::desc(i, gKo));
    const Vector2 tw = MeasureTextEx(gFont, line, static_cast<float>(size), 0);
    // 정수 좌표에 찍어야 글자가 또렷하다
    const int x = (art::W * scale - static_cast<int>(tw.x)) / 2;
    const int y = shop_layout::kBarY * scale + (shop_layout::kBarH * scale - static_cast<int>(tw.y)) / 2;
    DrawTextEx(gFont, line, Vector2{static_cast<float>(x), static_cast<float>(y)}, static_cast<float>(size), 0,
               result  ? kTierText[gacha::tier_of(s.log.best.species)]
               : i < 0 ? Color{140, 168, 148, 255}
                       : Color{255, 253, 242, 255});
}
