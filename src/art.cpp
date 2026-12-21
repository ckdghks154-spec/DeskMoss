// 시안 A (docs/art/art-board.html) 를 C++ 로 옮긴 것.
#include "art.h"

#include <cmath>
#include <cstring>
#include <unordered_map>
#include <utility>
#include <vector>

#include "palette.h"
#include "raylib.h"
#include "sprites.h"

namespace art {
namespace {

struct Pix {
    int w = 0, h = 0;
    std::vector<Color> px; // a == 0 이면 투명
};

struct Spr {
    Pix pix;
    Texture2D tex{};
};

constexpr Color kClear{0, 0, 0, 0};

bool gNight = false;
int gGardenW = 64;
int gSurf[W];
Spr gBed;
Spr gStatic[SPRITE_COUNT];
Spr gIcons[ICON_COUNT];
Spr gDigits[10];
std::unordered_map<int, Spr> gMoss;
uint8_t* gMask = nullptr;

// 빈 칸 중 4방향 이웃이 칠해진 곳에 외곽선. olFor(이웃 색들, 개수) 가 색을 고른다
template <class F> void outline(Pix& p, F olFor) {
    std::vector<Color> out = p.px;
    for (int y = 0; y < p.h; ++y)
        for (int x = 0; x < p.w; ++x) {
            int i = y * p.w + x;
            if (p.px[i].a) continue;
            Color nb[4];
            int n = 0;
            if (x > 0 && p.px[i - 1].a) nb[n++] = p.px[i - 1];
            if (x < p.w - 1 && p.px[i + 1].a) nb[n++] = p.px[i + 1];
            if (y > 0 && p.px[i - p.w].a) nb[n++] = p.px[i - p.w];
            if (y < p.h - 1 && p.px[i + p.w].a) nb[n++] = p.px[i + p.w];
            if (n) out[i] = olFor(nb, n);
        }
    p.px.swap(out);
}

using Key = std::pair<char, Color>;

template <size_t N, size_t M> Pix bake(const char* const (&rows)[N], const Key (&keys)[M], Color ol) {
    Pix p;
    p.w = static_cast<int>(std::strlen(rows[0])) + 2;
    p.h = static_cast<int>(N) + 2;
    p.px.assign(p.w * p.h, kClear);
    for (size_t y = 0; y < N; ++y)
        for (int x = 0; rows[y][x]; ++x)
            for (const Key& k : keys)
                if (k.first == rows[y][x]) p.px[(y + 1) * p.w + x + 1] = k.second;
    outline(p, [ol](const Color*, int) { return ol; });
    return p;
}

Texture2D upload(const Pix& p) {
    std::vector<Color> px = p.px;
    if (gNight)
        for (Color& c : px) c = pal::night(c);
    Image img{px.data(), p.w, p.h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D t = LoadTextureFromImage(img); // 픽셀은 GPU 로 복사된다
    SetTextureFilter(t, TEXTURE_FILTER_POINT);
    return t;
}

// ── 모스링: 타원 몸 + 술 장식 이끼 두건 + 새싹 + 얼굴 ──
constexpr int S = 20;
const float kFringe[S] = {0, 0, 0, .2f, .5f, .3f, .6f, .4f, .7f, .5f, .5f, .7f, .4f, .6f, .3f, .5f, .2f, 0, 0, 0};

bool isMossColor(Color c) {
    for (auto& v : pal::moss)
        for (Color m : v)
            if (pal::same(c, m)) return true;
    return false;
}

Pix makeMossling(const MossLook& o) {
    Pix p;
    p.w = p.h = S;
    p.px.assign(S * S, kClear);
    std::vector<uint8_t> cat(S * S, 0); // 1 이끼, 2 몸, 3 얼굴
    const Color* v = pal::moss[o.v & 3];
    float rx = 6 + 0.55f * o.sq, ry = 5.2f - 0.55f * o.sq, cx = 9.5f, cy = 17 - ry;
    auto P = [&](int x, int y, Color c, uint8_t k = 3) {
        if (x < 0 || y < 0 || x >= S || y >= S) return;
        p.px[y * S + x] = c;
        cat[y * S + x] = k;
    };
    for (int y = 0; y < S; ++y)
        for (int x = 0; x < S; ++x) {
            float nx = (x + .5f - cx) / rx, ny = (y + .5f - cy) / ry;
            float r = std::sqrt(nx * nx + ny * ny), a = std::atan2(ny, nx);
            if (r > 1 + (ny < 0 ? 0.09f * std::sin(a * 7 + 1) : 0)) continue;
            float dl = nx * 0.55f + ny * 0.75f;
            if (ny < -0.25f + kFringe[x] * 0.5f || (std::fabs(nx) > 0.78f && ny < 0.45f)) {
                Color c = dl < -0.6f ? v[0] : dl < -0.1f ? v[1] : dl < 0.45f ? v[2] : v[3];
                if (pal::same(c, v[2]) && (x * 3 + y * 5) % 7 == 0) c = v[3];
                if (pal::same(c, v[1]) && (x + y * 2) % 5 == 0) c = v[0];
                P(x, y, c, 1);
            } else {
                Color c = dl < -0.1f ? pal::bHi : dl < 0.25f ? pal::bBase : dl < 0.75f ? pal::bSh : pal::bDeep;
                P(x, y, c, 2);
            }
        }
    int top = 0;
    while (top < S && !p.px[top * S + 9].a) ++top;
    int s = o.sway;
    P(9, top - 1, v[2], 1); P(9, top - 2, v[2], 1); P(9, top - 3, v[3], 1);
    P(8, top - 2, v[1], 1); P(8, top - 3, v[1], 1); P(7, top - 3 - s, v[0], 1);
    P(10, top - 3 + s, v[1], 1); P(10, top - 4 + s, v[1], 1); P(11, top - 4 + s, v[0], 1);

    int ey = 0;
    while (ey < S && cat[ey * S + 9] != 2) ++ey;
    int eL = 7 + o.look, eR = eL + 4;
    for (int ex : {eL, eR}) {
        switch (o.eyes) {
        case EYES_OPEN:
            P(ex, ey, pal::eyeHi); P(ex + 1, ey, pal::eye); P(ex, ey + 1, pal::eye); P(ex + 1, ey + 1, pal::eye);
            break;
        case EYES_BLINK: P(ex, ey + 1, pal::eye); P(ex + 1, ey + 1, pal::eye); break;
        case EYES_SLEEP: P(ex, ey + 1, pal::mouth); P(ex + 1, ey + 1, pal::mouth); break;
        case EYES_HAPPY: P(ex, ey + 1, pal::eye); P(ex + 1, ey, pal::eye); P(ex + 2, ey + 1, pal::eye); break;
        }
    }
    P(eL - 1, ey + 2, pal::blush); P(eR + 2, ey + 2, pal::blush);
    P(eL + 2, ey + 2, pal::mouth);
    if (o.eyes == EYES_HAPPY) P(eL + 3, ey + 2, pal::mouth);
    if (o.foot != 1) { P(7, 17, pal::bSh); P(8, 17, pal::bDeep); }
    if (o.foot != 2) { P(11, 17, pal::bDeep); P(12, 17, pal::bSh); }

    Color capOl = pal::darken(v[3], 0.42f);
    outline(p, [capOl](const Color* nb, int n) {
        for (int i = 0; i < n; ++i)
            if (!isMossColor(nb[i])) return pal::bOl;
        return capOl;
    });
    return p;
}

int mossKey(const MossLook& o) {
    return (o.v & 3) | ((o.sq + 1) << 2) | (o.eyes << 4) | (o.foot << 6) | (o.sway << 8) | ((o.look + 1) << 9);
}

// ── 이끼 바닥 ──
Pix makeBed() {
    Pix p;
    p.w = W;
    p.h = H;
    p.px.assign(W * H, kClear);
    int x0 = garden_x0();
    for (int x = 0; x < W; ++x) gSurf[x] = H;
    for (int x = x0; x < W; ++x) {
        int s = 37 + static_cast<int>(std::lround(1.1 * std::sin(x * 0.33) + 0.9 * std::sin(x * 0.12 + 2)));
        if (x - x0 < 7) s += 7 - (x - x0);
        gSurf[x] = s;
        for (int y = s; y < H; ++y) {
            int k = y - s;
            Color c;
            if (k == 0) c = (x % 4 == 0 || (x * 7) % 11 == 0) ? pal::mHi : pal::mLi;
            else if (k <= 2) c = (x + y) % 2 ? pal::mLi : pal::mMid;
            else if (k <= 5) c = (x * 7 + y * 3) % 9 == 0 ? pal::mDk : pal::mMid;
            else if (k <= 7) c = (x * 3 + y) % 5 == 0 ? pal::mMid : pal::mDk;
            else c = (x * 5 + y) % 6 == 0 ? pal::soil : pal::mDeep;
            p.px[y * W + x] = c;
        }
    }
    outline(p, [](const Color*, int) { return pal::mOl; });
    return p;
}

Pix bakeDigit(const char* bits);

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
    for (int d = 0; d < 10; ++d) gDigits[d].pix = bakeDigit(spr::DIGITS[d]);
}

void buildIcons() {
    using namespace pal;
    gIcons[ICON_EXPAND].pix = bake(spr::ICON_EXPAND, {Key{'A', mHi}, Key{'G', mLi}, Key{'g', mMid}}, mOl);
    gIcons[ICON_ADOPT].pix = bake(spr::ICON_ADOPT, {Key{'g', mMid}, Key{'G', mHi}, Key{'e', eye}, Key{'W', eyeHi},
                                                    Key{'p', blush}, Key{'m', mouth}}, bOl);
    gIcons[ICON_SHOP].pix = bake(spr::ICON_SHOP, {Key{'c', coin}, Key{'C', coinHi}, Key{'d', coinSh}}, coinOl);
    gIcons[ICON_CHECK].pix = bake(spr::ICON_CHECK, {Key{'g', check}}, uiOl);
    gIcons[ICON_CLOSE].pix = bake(spr::ICON_CLOSE, {Key{'X', ui}}, uiOl);
    gIcons[ICON_MUSH].pix = bake(spr::DECOR_MUSH, {Key{'R', cap}, Key{'r', capSh}, Key{'S', spot}, Key{'t', stem},
                                                   Key{'T', stemSh}}, muOl);
    gIcons[ICON_PEBBLE].pix = bake(spr::DECOR_PEBBLE, {Key{'s', stone}, Key{'S', stoneSh}}, stOl);
    gIcons[ICON_LANTERN].pix = bake(spr::DECOR_LANTERN, {Key{'m', metal}, Key{'M', metalHi}, Key{'l', lampSh},
                                                         Key{'L', lamp}, Key{'W', lampHi}}, lampOl);
    gIcons[ICON_PUDDLE].pix = bake(spr::DECOR_PUDDLE, {Key{'w', water}, Key{'W', waterHi}}, waterOl);
    gIcons[ICON_FERN].pix = bake(spr::DECOR_FERN, {Key{'h', mHi}, Key{'l', mLi}, Key{'m', mMid}, Key{'d', mDk}}, mOl);
    gIcons[ICON_BENCH].pix = bake(spr::DECOR_BENCH, {Key{'W', woodHi}, Key{'w', wood}, Key{'d', woodSh}}, woodOl);
    gIcons[ICON_WINDMILL].pix = bake(spr::DECOR_WINDMILL, {Key{'B', blade}, Key{'b', bladeSh}, Key{'H', cap},
                                                           Key{'W', woodHi}, Key{'w', wood}, Key{'d', woodSh}}, woodOl);
    gIcons[ICON_GREENHOUSE].pix = bake(spr::DECOR_GREENHOUSE, {Key{'G', glassHi}, Key{'g', glass}, Key{'s', glassSh},
                                                               Key{'F', frame}, Key{'f', frameSh}}, frameOl);
}

Pix bakeDigit(const char* bits) {
    Pix p;
    p.w = 5;
    p.h = 7;
    p.px.assign(p.w * p.h, kClear);
    for (int j = 0; j < 5; ++j)
        for (int i = 0; i < 3; ++i)
            if (bits[j * 3 + i] == '1') p.px[(j + 1) * p.w + i + 1] = pal::ui;
    outline(p, [](const Color*, int) { return pal::uiOl; });
    return p;
}

void unloadAll() {
    for (Spr& s : gStatic)
        if (s.tex.id) UnloadTexture(s.tex), s.tex = {};
    for (Spr& s : gIcons)
        if (s.tex.id) UnloadTexture(s.tex), s.tex = {};
    for (Spr& s : gDigits)
        if (s.tex.id) UnloadTexture(s.tex), s.tex = {};
    if (gBed.tex.id) UnloadTexture(gBed.tex), gBed.tex = {};
    for (auto& kv : gMoss) UnloadTexture(kv.second.tex);
    gMoss.clear();
}

void uploadAll() {
    for (Spr& s : gStatic) s.tex = upload(s.pix);
    for (Spr& s : gIcons) s.tex = upload(s.pix);
    for (Spr& s : gDigits) s.tex = upload(s.pix);
    gBed.tex = upload(gBed.pix);
}

void blit(const Spr& s, int x, int y, bool flip) {
    DrawTextureRec(s.tex, Rectangle{0, 0, static_cast<float>(flip ? -s.pix.w : s.pix.w), static_cast<float>(s.pix.h)},
                   Vector2{static_cast<float>(x), static_cast<float>(y)}, WHITE);
    if (!gMask) return;
    for (int j = 0; j < s.pix.h; ++j)
        for (int i = 0; i < s.pix.w; ++i) {
            int X = x + i, Y = y + j;
            if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
            if (s.pix.px[j * s.pix.w + (flip ? s.pix.w - 1 - i : i)].a) gMask[Y * W + X] = 1;
        }
}

void blitOnGround(const Spr& s, int x, int lift, bool flip) {
    int cx = x + s.pix.w / 2;
    blit(s, x, surface_y(cx) - s.pix.h + 1 - lift, flip);
}
} // namespace

void init(int gardenWidth, bool night) {
    gGardenW = gardenWidth;
    gNight = night;
    buildStatic();
    buildIcons();
    gBed.pix = makeBed();
    uploadAll();
}

void shutdown() { unloadAll(); }

void set_night(bool night) {
    if (night == gNight) return;
    gNight = night;
    unloadAll();
    uploadAll();
}

void set_garden_width(int gardenWidth) {
    if (gardenWidth == gGardenW) return;
    gGardenW = gardenWidth;
    if (gBed.tex.id) UnloadTexture(gBed.tex);
    gBed.pix = makeBed();
    gBed.tex = upload(gBed.pix);
}

int garden_x0() { return W - gGardenW; }

int surface_y(int x) {
    int x0 = garden_x0();
    if (x < x0) x = x0;
    if (x >= W) x = W - 1;
    return gSurf[x];
}

int mossling_size() { return S; }

void begin_scene(uint8_t* mask) {
    gMask = mask;
    if (gMask) std::memset(gMask, 0, W * H);
    blit(gBed, 0, 0, false);
}

void draw(Sprite s, int x, int y, bool flip) { blit(gStatic[s], x, y, flip); }
void draw_on_ground(Sprite s, int x, int lift, bool flip) { blitOnGround(gStatic[s], x, lift, flip); }

void draw_mossling(const MossLook& look, int x, int lift, bool flip) {
    int key = mossKey(look);
    auto it = gMoss.find(key);
    if (it == gMoss.end()) {
        Spr s;
        s.pix = makeMossling(look);
        s.tex = upload(s.pix);
        it = gMoss.emplace(key, std::move(s)).first;
    }
    blitOnGround(it->second, x, lift, flip);
}

void draw_fireflies(int tick) {
    if (!gNight) return;
    int x0 = garden_x0();
    for (int f = 0; f < 6; ++f) {
        if ((tick + f * 3) % 10 >= 7) continue;
        int X = static_cast<int>(std::lround(x0 + 22 + f * (W - x0 - 30) / 6.0 + 5 * std::sin(tick * 0.3 + f)));
        int Y = static_cast<int>(std::lround(16 + 7 * std::sin(tick * 0.2 + f * 2)));
        if (X >= x0 && X < W && Y >= 0 && Y < H) DrawPixel(X, Y, pal::fly);
    }
}
void draw_number(long long n, int x, int y) {
    if (n < 0) n = 0;
    char buf[24];
    int len = 0;
    do { buf[len++] = static_cast<char>('0' + n % 10); n /= 10; } while (n && len < 20);
    for (int i = 0; i < len; ++i) blit(gDigits[buf[len - 1 - i] - '0'], x - 1 + i * 4, y - 1, false);
}

void draw_dew_counter(long long dew) {
    int x0 = garden_x0();
    blit(gStatic[DEW], x0 + 2, 1, false);
    draw_number(dew, x0 + 10, 3);
}

void draw_icon(Icon ic, int cx, int cy) {
    if (ic < 0 || ic >= ICON_COUNT) return;
    const Spr& s = gIcons[ic];
    blit(s, cx - s.pix.w / 2, cy - s.pix.h / 2, false);
}

void draw_decor(int kind, int cellX, int tick) {
    if (kind < 0 || kind >= 8) return;
    const Spr& s = gIcons[ICON_MUSH + kind];
    const int x = cellX + (16 - s.pix.w) / 2;
    const int y = surface_y(cellX + 8) - s.pix.h + 1;
    if (gNight && kind == 2) { // 작은 등불: 밤에 은은하게 빛난다 (기획안 5.3)
        Color glow = pal::lamp;
        glow.a = (tick % 16 < 8) ? 64 : 40;
        const int gx = x + s.pix.w / 2, gy = y + 5;
        for (int dy = -7; dy <= 7; ++dy)
            for (int dx = -7; dx <= 7; ++dx) {
                int d2 = dx * dx + dy * dy;
                if (d2 <= 49 && d2 > 6) DrawPixel(gx + dx, gy + dy, glow);
            }
    }
    blit(s, x, y, false);
}

void draw_panel(int x, int y, int w, int h) {
    DrawRectangle(x, y, w, h, pal::panelBg);
    DrawRectangleLines(x, y, w, h, pal::panelLine);
    if (!gMask) return;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            int X = x + i, Y = y + j;
            if (X >= 0 && Y >= 0 && X < W && Y < H) gMask[Y * W + X] = 1;
        }
}

void draw_highlight(int x, int y, int w, int h, bool ok) {
    DrawRectangle(x, y, w, h, ok ? pal::cellOk : pal::cellNo);
    DrawRectangleLines(x, y, w, h, ok ? pal::check : pal::heart);
    if (!gMask) return;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            int X = x + i, Y = y + j;
            if (X >= 0 && Y >= 0 && X < W && Y < H) gMask[Y * W + X] = 1;
        }
}

void draw_placement_cursor(int cellX, int tick, bool ok) {
    Color fill = ok ? pal::check : pal::heart;
    Color c = (tick % 8 < 4) ? pal::ui : fill;
    fill.a = 36;
    DrawRectangle(cellX, 6, 16, 41, fill);
    DrawRectangleLines(cellX, 6, 16, 41, c);
    if (!gMask) return;
    if (cellX < 0 || cellX + 16 > W) return;
    for (int Y = 6; Y < H; ++Y)
        for (int X = cellX; X < cellX + 16; ++X) gMask[Y * W + X] = 1;
}
} // namespace art
