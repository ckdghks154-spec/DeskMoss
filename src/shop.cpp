#include "shop.h"

#include <cstdio>
#include <cstring>

#include <algorithm>
#include <vector>

#include "art.h"
#include "gacha.h"
#include "raylib.h"
#include "strip_drag.h"
#include "strings.h"
#include "window_win32.h"

static_assert(shop_layout::kItems == str::kItemCount, "상점 품목 수와 이름 표 수가 같아야 한다");
static_assert(art::ICON_EXPAND == 0 && art::ICON_ADOPT == 1 && art::ICON_MUSH == 2 && art::ICON_GREENHOUSE == 9 &&
                  art::ICON_SHOP == 10 && art::ICON_UPG_LAST - art::ICON_UPG_0 + 1 == econ::kUpgCount &&
                  art::ICON_TAB_STAR - art::ICON_TAB_GARDEN + 1 == shop_layout::kTabCount &&
                  art::ICON_DUST_LAST - art::ICON_DUST_0 + 1 == dust::kItems,
              "상점 아이콘 순서 = 품목 순서 (넓히기·입양·장식 8종), 탭·업그레이드 수와 아이콘 수가 같아야 한다");

namespace {
bool gKo = true;
int gFontSize = 0; // 불러온 글꼴 크기 (px). 배율이 바뀌면 다시 불러온다
Font gFont{};

// 뽑기 결과 글자 색: 일반 연두 · 희귀 청록 · 전설 금 · 히든 분홍 (정원에서 터지는 색과 같은 계열)
constexpr Color kTierText[4] = {{190, 232, 150, 255}, {112, 224, 214, 255}, {255, 214, 92, 255}, {255, 168, 212, 255}};

struct ItemInfo {
    long long price = 0;
    bool available = false; // 지금 살 수 있거나(배치 가능) 옮기거나 쓸 수 있다
    bool badge = false;     // 체크 표시: 최대·보유(정원) · 쓰는 중(테마·액세서리)
    bool owned = false;     // 가격 대신 표시 (테마·액세서리는 가진 것, 성장은 최대)
    int level = -1;         // 성장: 지금 단계
};

ItemInfo item_info(int tab, int i, const econ::State& eco, const Garden& g, const Kit& kit) {
    ItemInfo inf;
    if (tab == shop_layout::kTabGrow) {
        inf.level = eco.upg[i];
        inf.price = static_cast<long long>(econ::price_upgrade(i, eco.upg[i]));
        inf.owned = inf.badge = inf.price < 0;
        inf.available = !inf.owned && eco.dew >= inf.price;
        return inf;
    }
    if (tab == shop_layout::kTabStar) { // 별가루로 산다
        inf.price = static_cast<long long>(dust::price(i, eco, kit));
        inf.level = i == dust::kBlessing ? eco.blessing : (i == dust::kLuck ? eco.luck : -1);
        inf.owned = inf.price < 0; // 축복·행운 최대, 반짝이는 정원 가짐
        inf.badge = inf.owned && (i != dust::kSparkle || kit.sparkle);
        inf.available = inf.owned ? i == dust::kSparkle : eco.stardust >= inf.price;
        return inf;
    }
    if (tab == shop_layout::kTabTheme) {
        inf.price = static_cast<long long>(kThemePrice[i]);
        inf.owned = kit_theme_owned(kit, i);
        inf.badge = kit.theme == i;
        inf.available = inf.owned || eco.dew >= inf.price;
        return inf;
    }
    if (tab == shop_layout::kTabAcc) {
        inf.price = static_cast<long long>(kAccPrice[i]);
        inf.owned = kit_acc_owned(kit, i);
        inf.badge = inf.owned && kit.accessory == i;
        inf.available = inf.owned || eco.dew >= inf.price;
        return inf;
    }
    if (i == 0) {
        inf.price = static_cast<long long>(garden_price_expand(g));
        inf.owned = inf.badge = g.boughtExpand >= econ::kMaxExpand;
        inf.available = !inf.badge && eco.dew >= inf.price;
    } else if (i == 1 && g.boughtAdopt >= econ::kMaxAdopt) { // 씨앗 주머니
        inf.price = gacha::kSeedBagPrice;
        inf.available = eco.dew >= inf.price;
    } else if (i == 1) {
        inf.price = static_cast<long long>(garden_price_adopt(g));
        inf.owned = inf.badge = g.boughtAdopt >= econ::kMaxAdopt;
        inf.available = !inf.badge && eco.dew >= inf.price;
    } else {
        int k = i - 2;
        inf.price = static_cast<long long>(econ::price_decor(k));
        inf.owned = inf.badge = g.has_decor(k);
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
    std::vector<const char*> texts = {" · ", "조정 종료", "Done", str::shop_hint(gKo), str::seed_name(gKo), str::seed_desc(gKo), str::in_use(gKo),
                                      str::tap_to_use(gKo), str::level_fmt(gKo), str::buy_to_use(gKo)};
    for (int i = 0; i < str::kItemCount; ++i) {
        texts.push_back(str::item(i, gKo));
        texts.push_back(str::desc(i, gKo));
    }
    for (int t = 0; t < str::kTabCount; ++t) {
        texts.push_back(str::tab(t, gKo));
        texts.push_back(str::tab_desc(t, gKo));
    }
    for (int i = 0; i < econ::kUpgCount; ++i) {
        texts.push_back(str::upg(i, gKo));
        texts.push_back(str::upg_desc(i, gKo));
    }
    for (int t = 0; t < kThemeCount; ++t) texts.push_back(str::theme_name(t, gKo));
    for (int i = 0; i < dust::kItems; ++i) {
        texts.push_back(str::dust_name(i, gKo));
        texts.push_back(str::dust_desc(i, gKo));
    }
    for (int a = 0; a < kAccCount; ++a) texts.push_back(str::acc_name(a, gKo));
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
    // 픽셀 그림에 맞춰 픽셀 한글 글꼴(갈무리9, exe 리소스)을 먼저 쓴다. 갈무리9 는 10px 격자로 그려져
    // 10 의 정수배 크기로 구워야 또렷하다. 리소스가 없으면 Windows 기본 글꼴(기획안 6장)로
    const unsigned char* ttf = nullptr;
    int ttfSize = 0;
    if (dm_pixel_font(&ttf, &ttfSize))
        gFont = LoadFontFromMemory(".ttf", ttf, ttfSize, size, cps.data(), static_cast<int>(cps.size()));
    if (gFont.texture.id == 0) {
        const char* path = gKo ? "C:/Windows/Fonts/malgun.ttf" : "C:/Windows/Fonts/segoeui.ttf";
        gFont = LoadFontEx(path, size * 9 / 10, cps.data(), static_cast<int>(cps.size()));
    }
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

void shop_draw_button(const ShopState& s, int dx) {
    using namespace shop_layout;
    art::draw_plate(kButtonX + dx, kButtonY, kButtonW, kButtonH, s.hoverButton ? art::PLATE_BUTTON_HOVER : art::PLATE_BUTTON);
    art::draw_icon(art::ICON_SHOP, kButtonX + dx + kButtonW / 2, kButtonY + kButtonH / 2);
}

// 숫자를 cx 가운데에 (3×5, 간격 4)
static void centered_number(long long n, int cx, int y, bool dim) {
    int len = 1;
    for (long long p = n; p >= 10; p /= 10) ++len;
    art::draw_number(n, cx - (len * 4 - 1) / 2, y, dim);
}

void shop_draw(const ShopState& s, const econ::State& eco, const Garden& g, const Kit& kit) {
    using namespace shop_layout;
    constexpr int kIconY = kCellY + 11, kPriceY = kCellY + 23;
    art::draw_plate(0, 0, art::W, art::H, art::PLATE_PANEL);
    // 가진 재화 — 패널이 정원의 이슬 표시를 덮으므로 여기에 다시 보여 준다. 별가루 탭에서는 별가루
    art::draw_plate(kWalletX, kWalletY, kWalletW, kWalletH, art::PLATE_BAR);
    if (s.tab == kTabStar) art::draw_icon(art::ICON_TAB_STAR, kWalletX + 5, kWalletY + 7);
    else art::draw(art::DEW, kWalletX + 2, kWalletY + 4);
    art::draw_number(s.tab == kTabStar ? eco.stardust : eco.dew, kWalletX + 10, kWalletY + 5, false);
    // 탭 4개: 고른 탭은 밝은 판
    for (int t = 0; t < kTabCount; ++t) {
        const int x = kWalletX + t * kTabStep;
        const art::Plate plate = t == s.tab ? art::PLATE_CELL_OK : (t == s.hoverTab ? art::PLATE_BUTTON_HOVER : art::PLATE_CELL);
        art::draw_plate(x, kTabY, kTabW, kTabH, plate);
        art::draw_icon(static_cast<art::Icon>(art::ICON_TAB_GARDEN + t), x + kTabW / 2, kTabY + kTabH / 2);
    }
    for (int i = 0; i < kTabItems[s.tab]; ++i) {
        const int x = kX0 + i * kItemW, cx = x + (kItemW - 1) / 2;
        const ItemInfo inf = item_info(s.tab, i, eco, g, kit);
        const art::Plate plate = s.hoverItem != i ? art::PLATE_CELL : inf.available ? art::PLATE_CELL_OK : art::PLATE_CELL_NO;
        art::draw_plate(x, kCellY, kItemW - 1, kCellH, plate);
        if (s.tab == kTabGarden) // ICON_EXPAND=0 … = 품목 순서
            art::draw_icon(i == 1 && s.seedMode ? art::ICON_SEED : static_cast<art::Icon>(i), cx, kIconY);
        else if (s.tab == kTabGrow) {
            art::draw_icon(static_cast<art::Icon>(art::ICON_UPG_0 + i), cx, kIconY);
            if (inf.level > 0 && !inf.owned) art::draw_number(inf.level, x + 3, kCellY + 3, false); // 지금 단계 (왼쪽 위)
        } else if (s.tab == kTabStar) {
            art::draw_icon(static_cast<art::Icon>(art::ICON_DUST_0 + i), cx, kIconY);
            if (inf.level > 0 && !inf.owned) art::draw_number(inf.level, x + 3, kCellY + 3, false);
        } else if (s.tab == kTabTheme) art::draw_theme_swatch(i, cx, kIconY);
        else art::draw_accessory_icon(i, cx, kIconY);
        if (inf.badge) art::draw_icon(art::ICON_CHECK, x + kItemW - 5, kCellY + 4);
        if (inf.owned && (s.tab == kTabGarden || s.tab == kTabGrow || (s.tab == kTabStar && i != dust::kSparkle)))
            art::draw_max(cx - 5, kPriceY); // 다 샀으면 가격 대신 MAX
        else if (!inf.owned) centered_number(inf.price, cx, kPriceY, !inf.available);
    }
    art::draw_plate(kCloseX, kCellY, kCloseS, kCloseS, s.hoverClose ? art::PLATE_CELL_NO : art::PLATE_CELL);
    art::draw_icon(art::ICON_CLOSE, kCloseX + kCloseS / 2, kCellY + kCloseS / 2);
    art::draw_plate(kWalletX, kBarY, art::W - kWalletX * 2, kBarH, art::PLATE_BAR);
}

void shop_draw_nudge(const econ::State& eco, const Garden& g, int tick, int dx) {
    if (!shop_has_deal(eco, g) || tick % 16 >= 10) return; // 2초 중 1.25초 켜짐
    using namespace shop_layout;
    // 클릭 마스크는 건드리지 않는다 (불빛 때문에 클릭이 막히지 않게)
    DrawRectangle(kButtonX + dx + kButtonW - 4, kButtonY + 1, 3, 3, Color{27, 29, 34, 255});
    DrawRectangle(kButtonX + dx + kButtonW - 3, kButtonY + 2, 1, 1, Color{150, 236, 120, 255});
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
        else std::snprintf(out, size, gKo ? "%s · %s · 별 %d개 · 별가루 +%d" : "%s · %s · %d stars · +%d stardust", tier, name,
                           r.stars, r.stardust);
        return;
    }
    int n = std::snprintf(out, size, gKo ? "%d번" : "%d pulls", log.count);
    if (log.dust) n += std::snprintf(out + n, size - n, gKo ? " · 별가루 +%d" : " · +%d stardust", log.dust);
    for (int t = 0; t < 4; ++t)
        if (log.tiers[t]) n += std::snprintf(out + n, size - n, " · %s %d", str::tier(t, gKo), log.tiers[t]);
    std::snprintf(out + n, size - n, " · %s", name);
}

void shop_draw_text(const ShopState& s, const econ::State& eco, const Kit& kit, int scale) {
    using namespace shop_layout;
    if (!s.open) return;
    const int size = 10 * scale; // 갈무리9 격자(10px)의 정수배
    ensure_font(size);
    if (gFont.texture.id == 0) return; // 글꼴이 없으면 설명만 생략 (아이콘·가격은 그대로)
    const int i = s.hoverItem < kTabItems[s.tab] ? s.hoverItem : -1;
    const bool seed = s.tab == kTabGarden && i == 1 && s.seedMode;
    const bool result = s.tab == kTabGarden && i == 1 && s.log.count > 0;
    char line[256];
    if (result) draw_result_line(s.log, line, sizeof line);
    else if (s.hoverTab >= 0) std::snprintf(line, sizeof line, "%s · %s", str::tab(s.hoverTab, gKo), str::tab_desc(s.hoverTab, gKo));
    else if (i < 0) std::snprintf(line, sizeof line, "%s", str::shop_hint(gKo));
    else if (s.tab == kTabGrow) {
        char lv[32];
        std::snprintf(lv, sizeof lv, str::level_fmt(gKo), eco.upg[i], econ::kUpgMax[i]);
        std::snprintf(line, sizeof line, "%s · %s · %s", str::upg(i, gKo), lv, str::upg_desc(i, gKo));
    } else if (s.tab == kTabStar) {
        char lv[32] = "";
        if (i == dust::kBlessing) std::snprintf(lv, sizeof lv, str::level_fmt(gKo), eco.blessing, dust::kBlessMax);
        if (i == dust::kLuck) std::snprintf(lv, sizeof lv, str::level_fmt(gKo), eco.luck, dust::kLuckMax);
        const char* tail = i == dust::kSparkle && kit.sparkleOwned ? (kit.sparkle ? str::in_use(gKo) : str::tap_to_use(gKo)) : str::dust_desc(i, gKo);
        if (lv[0]) std::snprintf(line, sizeof line, "%s · %s · %s", str::dust_name(i, gKo), lv, tail);
        else std::snprintf(line, sizeof line, "%s · %s", str::dust_name(i, gKo), tail);
    } else if (s.tab == kTabTheme || s.tab == kTabAcc) {
        const bool theme = s.tab == kTabTheme;
        const bool owned = theme ? kit_theme_owned(kit, i) : kit_acc_owned(kit, i);
        const bool used = theme ? kit.theme == i : kit.accessory == i;
        std::snprintf(line, sizeof line, "%s · %s", theme ? str::theme_name(i, gKo) : str::acc_name(i, gKo),
                      used ? str::in_use(gKo) : owned ? str::tap_to_use(gKo) : str::buy_to_use(gKo));
    } else
        std::snprintf(line, sizeof line, "%s · %s", seed ? str::seed_name(gKo) : str::item(i, gKo),
                      seed ? str::seed_desc(gKo) : str::desc(i, gKo));
    Vector2 tw = MeasureTextEx(gFont, line, static_cast<float>(size), 0);
    // 설명 줄보다 길면 끝을 잘라 '..' — 픽셀 글꼴은 줄여 그리면 흐려지므로 크기는 그대로 둔다
    const float maxW = static_cast<float>((art::W - kWalletX * 2 - 4) * scale);
    for (size_t n = std::strlen(line); tw.x > maxW && n > 4;) {
        do --n; while (n > 0 && (static_cast<unsigned char>(line[n]) & 0xC0) == 0x80); // UTF-8 글자 단위로
        std::snprintf(line + n, sizeof line - n, "..");
        tw = MeasureTextEx(gFont, line, static_cast<float>(size), 0);
    }
    // 정수 좌표에 찍어야 글자가 또렷하다
    const int x = (art::W * scale - static_cast<int>(tw.x)) / 2;
    const int y = kBarY * scale + (kBarH * scale - static_cast<int>(tw.y)) / 2;
    DrawTextEx(gFont, line, Vector2{static_cast<float>(x), static_cast<float>(y)}, static_cast<float>(size), 0,
               result                    ? kTierText[gacha::tier_of(s.log.best.species)]
               : (i < 0 && s.hoverTab < 0) ? Color{140, 168, 148, 255}
                                           : Color{255, 253, 242, 255});
}

void shop_draw_move_done(bool hover, int scale) {
    const int x = kMoveDoneX * scale, y = kMoveDoneY * scale, w = kMoveDoneW * scale, h = kMoveDoneH * scale;
    const int b = scale > 0 ? scale : 1;
    const Color border{255, 214, 102, 255};
    const Color fill = hover ? Color{58, 62, 50, 245} : Color{27, 29, 34, 240};
    DrawRectangle(x, y, w, h, border);
    DrawRectangle(x + b, y + b, w - 2 * b, h - 2 * b, fill);
    const int size = 10 * scale;
    ensure_font(size);
    if (gFont.texture.id == 0) return;
    const char* line = gKo ? "조정 종료" : "Done";
    const Vector2 tw = MeasureTextEx(gFont, line, static_cast<float>(size), 0);
    const int tx = x + (w - static_cast<int>(tw.x)) / 2;
    const int ty = y + (h - static_cast<int>(tw.y)) / 2;
    DrawTextEx(gFont, line, Vector2{static_cast<float>(tx), static_cast<float>(ty)}, static_cast<float>(size), 0,
               hover ? Color{255, 253, 220, 255} : Color{255, 253, 242, 255});
}
