// 시안 A (docs/art/art-board.html) 를 C++ 로 옮긴 것 + 품질 기준(docs/art/quality-bar.md) 개선.
// 이 파일: 상태·굽기·장식. 모스링은 art_moss.cpp, 숫자·상점 UI 는 art_ui.cpp, 이끼 바닥·소품·나비는 art_env.cpp.
#include "art.h"

#include <cmath>
#include <unordered_map>
#include <utility>

#include "art_internal.h"
#include "palette.h"
#include "sprites.h"

namespace art {
using namespace detail;
namespace {
bool gNight = false;
int gTheme = 0; // 꾸미기 키트 색 테마
int gGardenW = 64;
bool gRightRound = false; // 화면 끝에 붙지 않은 띠: 오른쪽 끝도 둥글게 닫는다
int gSurf[W];
Spr gStatic[SPRITE_COUNT];
Spr gIcons[ICON_COUNT];
std::unordered_map<int, Spr> gMoss;
uint8_t* gMask = nullptr;

void buildStatic() {
    using namespace pal;
    gStatic[DEW].pix = bake(spr::DEW, {Key{'A', dew}, Key{'a', dewSh}, Key{'W', eyeHi}}, dewOl);
    gStatic[DEW_T].pix = bake(spr::DEW_T, {Key{'A', dew}, Key{'a', dewSh}}, dewOl);
    gStatic[FERN].pix = bake(spr::FERN, {Key{'h', mHi}, Key{'l', mLi}, Key{'m', mMid}, Key{'d', mDk}}, mOl);
    gStatic[FLOWER].pix =
        bake(spr::FLOWER, {Key{'p', pet}, Key{'q', petSh}, Key{'c', cen}, Key{'m', mMid}, Key{'l', mLi}}, flOl);
    gStatic[DAISY].pix = bake(spr::DAISY, {Key{'w', wpet}, Key{'c', cen}, Key{'m', mMid}, Key{'l', mLi}}, mOl);
    gStatic[MUSH].pix =
        bake(spr::MUSH, {Key{'R', cap}, Key{'r', capSh}, Key{'S', spot}, Key{'t', stem}, Key{'T', stemSh}}, muOl);
    gStatic[MUSH2].pix =
        bake(spr::MUSH2, {Key{'R', cap}, Key{'r', capSh}, Key{'S', spot}, Key{'t', stem}, Key{'T', stemSh}}, muOl);
    gStatic[STONE].pix = bake(spr::STONE, {Key{'s', stone}, Key{'S', stoneSh}}, stOl);
    gStatic[HEART].pix = bake(spr::HEART, {Key{'H', heart}, Key{'W', eyeHi}}, hOl);
    gStatic[ZZ].pix = bake(spr::ZZ, {Key{'z', zz}}, zOl);
    gStatic[TUFT_A].pix = bake(spr::TUFT_A, {Key{'h', mHi}, Key{'l', mLi}, Key{'m', mMid}}, mOl);
    gStatic[TUFT_B].pix = bake(spr::TUFT_B, {Key{'h', mHi}, Key{'l', mLi}, Key{'m', mMid}}, mOl);
    gStatic[CLOVER].pix = bake(spr::CLOVER, {Key{'c', clover}, Key{'m', mMid}}, mOl);
    gStatic[BUTTERCUP].pix = bake(spr::BUTTERCUP, {Key{'y', butter}, Key{'Y', butterSh}, Key{'m', mMid}, Key{'l', mLi}}, butterOl);
    gStatic[FORGET].pix = bake(spr::FORGET, {Key{'n', forget}, Key{'c', cen}, Key{'m', mMid}, Key{'l', mLi}}, forgetOl);
    gStatic[TULIP].pix = bake(spr::TULIP, {Key{'o', tulip}, Key{'O', tulipSh}, Key{'m', mMid}, Key{'l', mLi}}, tulipOl);
    gStatic[LAVENDER].pix = bake(spr::LAVENDER, {Key{'u', lav}, Key{'U', lavSh}, Key{'m', mMid}, Key{'l', mLi}}, lavOl);
    gStatic[PEBBLE].pix = bake(spr::PEBBLE, {Key{'s', stone}, Key{'S', stoneSh}}, stOl);
    gStatic[BFLY_A].pix = bake(spr::BFLY_A, {Key{'y', bfly}, Key{'Y', bflyB}, Key{'b', bflyOl}}, bflyOl);
    gStatic[BFLY_B].pix = bake(spr::BFLY_B, {Key{'y', bfly}, Key{'Y', bflyB}, Key{'b', bflyOl}}, bflyOl);
    gStatic[PLUS_ONE].pix = bake(spr::PLUS_ONE, {Key{'X', dew}}, dewOl);
}

// 투명한 가장자리를 잘라 낸다 (아이콘 가운데 맞춤용)
Pix trim(const Pix& p) {
    int x0 = p.w, y0 = p.h, x1 = -1, y1 = -1;
    for (int y = 0; y < p.h; ++y)
        for (int x = 0; x < p.w; ++x)
            if (p.px[y * p.w + x].a) {
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                y1 = y;
            }
    if (x1 < 0) return p;
    Pix o;
    o.w = x1 - x0 + 1;
    o.h = y1 - y0 + 1;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) o.px.push_back(p.px[y * p.w + x]);
    return o;
}

void buildIcons() {
    using namespace pal;
    gIcons[ICON_EXPAND].pix = bake(spr::ICON_EXPAND, {Key{'A', mHi}, Key{'G', mLi}, Key{'g', mMid}}, mOl);
    gIcons[ICON_ADOPT].pix = trim(make_mossling(MossLook{})); // 실제 모스링 그림 그대로
    gIcons[ICON_SHOP].pix = bake(spr::ICON_SHOP, {Key{'R', cap}, Key{'r', capSh}, Key{'W', spot}, Key{'w', stemSh}, Key{'B', stem},
                                                  Key{'d', wood}, Key{'G', water}, Key{'g', waterHi}}, muOl);
    gIcons[ICON_SEED].pix = bake(spr::ICON_SEED, {Key{'b', mLi}, Key{'c', wood}, Key{'C', woodHi}, Key{'d', woodSh}}, woodOl);
    gIcons[ICON_CHECK].pix = bake(spr::ICON_CHECK, {Key{'g', check}}, uiOl);
    gIcons[ICON_CLOSE].pix = bake(spr::ICON_CLOSE, {Key{'X', ui}}, uiOl);
    // 탭 아이콘은 7px 판 안에 들어가게 외곽선 없이
    gIcons[ICON_TAB_GARDEN].pix = bake(spr::ICON_TAB_GARDEN, {Key{'g', mLi}, Key{'d', wood}}, kClear);
    gIcons[ICON_TAB_GROW].pix = bake(spr::ICON_TAB_GROW, {Key{'a', check}}, kClear);
    gIcons[ICON_TAB_THEME].pix = bake(spr::ICON_TAB_THEME, {Key{'r', cap}, Key{'y', coin}, Key{'g', mLi}, Key{'b', water}}, kClear);
    gIcons[ICON_TAB_ACC].pix = bake(spr::ICON_TAB_ACC, {Key{'b', water}, Key{'B', waterOl}}, kClear);
    gIcons[ICON_TAB_STAR].pix = bake(spr::ICON_TAB_STAR, {Key{'s', coin}, Key{'S', coinHi}}, kClear);
    {
        const Key keys[] = {Key{'b', mLi}, Key{'r', glass}, Key{'R', glassHi}, Key{'y', coin}, Key{'Y', coinHi},
                            Key{'s', coin}, Key{'S', coinHi}, Key{'g', mLi}, Key{'G', mHi}, Key{'d', wood}};
        for (int i = 0; i < 5; ++i)
            gIcons[ICON_DUST_0 + i].pix = bake(spr::ICON_DUST[i], 7, keys, static_cast<int>(sizeof keys / sizeof keys[0]), uiOl);
    }
    {
        const Key keys[] = {Key{'d', water}, Key{'k', stoneSh}, Key{'K', stone}, Key{'w', glassHi}, Key{'p', check},
                            Key{'W', waterHi}, Key{'c', wood},   Key{'C', woodHi}, Key{'h', heart}};
        for (int i = 0; i < 5; ++i)
            gIcons[ICON_UPG_0 + i].pix = bake(spr::ICON_UPG[i], 7, keys, static_cast<int>(sizeof keys / sizeof keys[0]), uiOl);
    }
    for (int k = 0; k < 8; ++k)
        if (k != 6) gIcons[ICON_MUSH + k].pix = bake_decor(k, 0); // 풍차 상점 아이콘은 따로 굽는다
    gIcons[ICON_WINDMILL].pix = bake(spr::DECOR_WINDMILL, {Key{'B', blade}, Key{'b', bladeSh}, Key{'H', cap},
                                                           Key{'W', woodHi}, Key{'w', wood}, Key{'d', woodSh}}, woodOl);
    decor_build();
}

void unloadAll() {
    for (Spr& s : gStatic) unload(s);
    for (auto& kv : gMoss) unload(kv.second);
    for (Spr& s : gIcons) unload(s);
    decor_unload();
    gMoss.clear();
    env_unload();
}

void uploadAll() {
    for (Spr& s : gStatic) s.tex = upload(s.pix);
    for (Spr& s : gIcons) s.tex = upload_ui(s.pix); // UI 는 밤에도 또렷하게
    decor_upload();
    env_upload();
}
} // namespace

namespace detail {
uint8_t* mask() { return gMask; }

Pix bake(const char* const* rows, int n, const Key* keys, int nk, Color ol) {
    Pix p;
    p.w = static_cast<int>(std::strlen(rows[0])) + 2;
    p.h = n + 2;
    p.px.assign(p.w * p.h, kClear);
    for (int y = 0; y < n; ++y)
        for (int x = 0; rows[y][x]; ++x)
            for (int k = 0; k < nk; ++k)
                if (keys[k].ch == rows[y][x]) p.px[(y + 1) * p.w + x + 1] = keys[k].c;
    outline(p, [ol](const Color*, int) { return ol; });
    return p;
}

bool night() { return gNight; }

Texture2D upload(const Pix& p, bool softNight) {
    Pix q = p;
    for (Color& c : q.px) c = pal::themed(c, gTheme);
    if (gNight)
        for (Color& c : q.px) c = softNight ? pal::nightSoft(c) : pal::night(c);
    return upload_ui(q);
}

Texture2D upload_ui(const Pix& p) {
    Image img{const_cast<Color*>(p.px.data()), p.w, p.h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D t = LoadTextureFromImage(img); // 픽셀은 GPU 로 복사된다
    SetTextureFilter(t, TEXTURE_FILTER_POINT);
    return t;
}

void unload(Spr& s) {
    if (s.tex.id) UnloadTexture(s.tex);
    s.tex = {};
}

int sprite_w(Sprite s) { return gStatic[s].pix.w; }
uint8_t* mask_buf() { return gMask; }

void blit(const Spr& s, int x, int y, bool flip, Color tint) {
    DrawTextureRec(s.tex, Rectangle{0, 0, static_cast<float>(flip ? -s.pix.w : s.pix.w), static_cast<float>(s.pix.h)},
                   Vector2{static_cast<float>(x), static_cast<float>(y)}, tint);
    if (!gMask) return;
    for (int j = 0; j < s.pix.h; ++j)
        for (int i = 0; i < s.pix.w; ++i) {
            int X = x + i, Y = y + j;
            if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
            if (s.pix.px[j * s.pix.w + (flip ? s.pix.w - 1 - i : i)].a) gMask[Y * W + X] = 1;
        }
}

static float smooth(float t) { return t * t * (3 - 2 * t); }

float noise1(float x) {
    int i = static_cast<int>(std::floor(x));
    float f = smooth(x - static_cast<float>(i));
    return hash01(i) * (1 - f) + hash01(i + 1) * f;
}

float noise2(float x, float y) {
    int i = static_cast<int>(std::floor(x)), j = static_cast<int>(std::floor(y));
    float fx = smooth(x - static_cast<float>(i)), fy = smooth(y - static_cast<float>(j));
    float a = hash01(i, j) * (1 - fx) + hash01(i + 1, j) * fx;
    float b = hash01(i, j + 1) * (1 - fx) + hash01(i + 1, j + 1) * fx;
    return a * (1 - fy) + b * fy;
}
} // namespace detail

void init(int gardenWidth, bool isNight) {
    gGardenW = gardenWidth;
    gNight = isNight;
    buildStatic();
    env_build(garden_x0(), gSurf, false, gRightRound);
    buildIcons();
    uploadAll();
}

void shutdown() {
    unloadAll();
    ui_unload();
}

void set_theme(int theme) { if (theme != gTheme) { gTheme = theme; unloadAll(); uploadAll(); } }

void set_night(bool isNight) {
    if (isNight == gNight) return;
    gNight = isNight;
    unloadAll();
    uploadAll();
}

void set_garden_width(int gardenWidth) {
    if (gardenWidth == gGardenW) return;
    gGardenW = gardenWidth;
    env_unload();
    env_build(garden_x0(), gSurf, true, gRightRound);
    env_upload();
}

void set_garden_right_round(bool round) {
    if (round == gRightRound) return;
    gRightRound = round;
    env_unload();
    env_build(garden_x0(), gSurf, false, gRightRound);
    env_upload();
}

int garden_x0() { return W - gGardenW; }

int surface_y(int x) {
    int x0 = garden_x0();
    if (x < x0) x = x0;
    if (x >= W) x = W - 1;
    return gSurf[x];
}

int mossling_size() { return kMossSize; }

void begin_scene(uint8_t* mask) {
    gMask = mask;
    if (gMask) std::memset(gMask, 0, W * H);
    env_draw_bed();
}

void draw(Sprite s, int x, int y, bool flip) { blit(gStatic[s], x, y, flip); }

void draw_on_ground(Sprite s, int x, int lift, bool flip) {
    const Spr& sp = gStatic[s];
    blit(sp, x, surface_y(x + sp.pix.w / 2) - sp.pix.h + 1 - lift, flip);
}

void draw_mossling(const MossLook& look, int x, int lift, bool flip) {
    int key = moss_key(look);
    auto it = gMoss.find(key);
    if (it == gMoss.end()) {
        Spr s;
        s.pix = make_mossling(look);
        s.tex = upload(s.pix, true); // 밤에도 모스링 색은 살린다 (Q9)
        it = gMoss.emplace(key, std::move(s)).first;
    }
    // 접지 그림자 (Q5): 발밑 이끼 윗면 2줄을 어둡게. 점프하면 작아진다
    int cx = x + kMossSize / 2, sy = surface_y(cx);
    int half = lift >= 3 ? 3 : 5;
    const Color dk = pal::themed(pal::mDk, gTheme), mid = pal::themed(pal::mMid, gTheme);
    Color sh = gNight ? pal::night(dk) : dk, sh2 = gNight ? pal::night(mid) : mid;
    DrawRectangle(cx - half, sy, half * 2, 1, sh);
    DrawRectangle(cx - half + 1, sy + 1, half * 2 - 2, 1, sh2);
    const Spr& sp = it->second;
    blit(sp, x, sy - sp.pix.h + 1 - lift, flip);
}

void draw_icon(Icon ic, int cx, int cy) {
    if (ic < 0 || ic >= ICON_COUNT) return;
    const Spr& s = gIcons[ic];
    blit(s, cx - s.pix.w / 2, cy - s.pix.h / 2, false);
}

void draw_sparkles(int tick) {
    // 반짝이는 정원 (별가루): 정원 위 하늘에 별 14개가 저마다 박자로 반짝인다 (큰 별 → 작은 별 → 점 → 잠깐 쉼).
    // 색은 금·흰·하늘, 20초마다 별똥별. 왼쪽 위 이슬 표시 자리는 비운다. 클릭 마스크는 안 건드린다.
    static const Color kTint[3] = {pal::coinHi, pal::ui, pal::waterHi};
    const int x0 = garden_x0(), span = W - x0 - 8 > 1 ? W - x0 - 8 : 1;
    for (int i = 0; i < 14; ++i) {
        const int x = x0 + 4 + (i * 23 + 7) % span;
        const int y = 3 + (i * 7 + 3) % 22;
        if (y < 12 && x < x0 + 60) continue; // 이슬·별가루 표시 위
        const int ph = (tick + i * 9) % 30;
        const Color c = kTint[i % 3];
        auto plus = [&](int d, Color arm) {
            DrawPixel(x - d, y, arm); DrawPixel(x + d, y, arm); DrawPixel(x, y - d, arm); DrawPixel(x, y + d, arm);
        };
        if (ph < 3) { DrawPixel(x, y, c); plus(1, c); plus(2, pal::coin); }
        else if (ph < 9) { DrawPixel(x, y, c); plus(1, pal::coin); }
        else if (ph < 20) DrawPixel(x, y, c);
    }
    const int s = tick % 160; // 별똥별: 20초마다 1.5초 동안 오른쪽 위에서 왼쪽 아래로
    if (s < 12) {
        const int hx = W - 12 - s * 6, hy = 2 + s;
        for (int k = 0; k < 6; ++k) {
            const int px = hx + k * 2, py = hy - k / 2;
            if (px >= x0 + 60 && px < W) DrawPixel(px, py, k == 0 ? pal::ui : (k < 3 ? pal::coinHi : pal::coin));
        }
    }
}

void draw_theme_swatch(int theme, int cx, int cy) {
    using namespace pal;
    // 작은 이끼 언덕: 위가 밝고 아래가 어둡다. 판 위 UI 라 밤에도 어둡게 하지 않는다
    const int x = cx - 6, y = cy - 4;
    DrawRectangle(x + 3, y, 7, 1, themed(mOl, theme));
    DrawRectangle(x + 1, y + 1, 11, 1, themed(mOl, theme));
    DrawRectangle(x, y + 2, 13, 7, themed(mOl, theme));
    DrawRectangle(x + 3, y + 1, 7, 2, themed(mHi, theme));
    DrawRectangle(x + 1, y + 3, 11, 2, themed(mLi, theme));
    DrawRectangle(x + 1, y + 5, 11, 2, themed(mMid, theme));
    DrawRectangle(x + 1, y + 7, 11, 1, themed(mDk, theme));
    DrawPixel(x + 4, y + 2, themed(clover, theme));
    DrawPixel(x + 8, y + 4, themed(clover, theme));
}

} // namespace art
