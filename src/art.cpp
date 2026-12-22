// 시안 A (docs/art/art-board.html) 를 C++ 로 옮긴 것 + 품질 기준(docs/art/quality-bar.md) 개선.
// 이 파일: 상태·굽기·모스링·숫자·UI. 이끼 바닥·소품·나비는 art_env.cpp.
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
int gSurf[W];
Spr gStatic[SPRITE_COUNT];
Spr gIcons[ICON_COUNT];
Spr gDigits[10];
Spr gMax[3];
std::unordered_map<int, Spr> gMoss;
uint8_t* gMask = nullptr;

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
    if (o.sprout) {
        P(9, top - 1, v[2], 1); P(9, top - 2, v[2], 1); P(9, top - 3, v[3], 1);
        P(8, top - 2, v[1], 1); P(8, top - 3, v[1], 1); P(7, top - 3 - s, v[0], 1);
        P(10, top - 3 + s, v[1], 1); P(10, top - 4 + s, v[1], 1); P(11, top - 4 + s, v[0], 1);
    }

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
    return (o.v & 3) | ((o.sq + 1) << 2) | (o.eyes << 4) | (o.foot << 6) | (o.sway << 8) | ((o.look + 1) << 9) | (o.sprout ? 0 : 1 << 11);
}

Pix bakeDigit(const char* bits) {
    Pix p;
    p.w = 3;
    p.h = 5;
    p.px.assign(p.w * p.h, kClear);
    for (int i = 0; i < 15; ++i)
        if (bits[i] == '1') p.px[i] = pal::ui; // 판 위에 그리므로 외곽선 없음 (Q7)
    return p;
}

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
    gStatic[PEBBLE].pix = bake(spr::PEBBLE, {Key{'s', stone}, Key{'S', stoneSh}}, stOl);
    gStatic[BFLY_A].pix = bake(spr::BFLY_A, {Key{'y', bfly}, Key{'Y', bflyB}, Key{'b', bflyOl}}, bflyOl);
    gStatic[BFLY_B].pix = bake(spr::BFLY_B, {Key{'y', bfly}, Key{'Y', bflyB}, Key{'b', bflyOl}}, bflyOl);
    for (int d = 0; d < 10; ++d) gDigits[d].pix = bakeDigit(spr::DIGITS[d]);
    for (int d = 0; d < 3; ++d) gMax[d].pix = bakeDigit(spr::MAX_GLYPHS[d]);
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

void unloadAll() {
    for (Spr& s : gStatic) unload(s);
    for (Spr& s : gDigits) unload(s);
    for (Spr& s : gMax) unload(s);
    for (auto& kv : gMoss) unload(kv.second);
    for (Spr& s : gIcons) unload(s);
    gMoss.clear();
    env_unload();
}

void uploadAll() {
    for (Spr& s : gStatic) s.tex = upload(s.pix);
    for (Spr& s : gIcons) s.tex = upload(s.pix);
    for (Spr& s : gDigits) s.tex = upload(s.pix);
    for (Spr& s : gMax) s.tex = upload(s.pix);
    env_upload();
}
} // namespace

namespace detail {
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
    std::vector<Color> px = p.px;
    for (Color& c : px) c = pal::themed(c, gTheme);
    if (gNight)
        for (Color& c : px) c = softNight ? pal::nightSoft(c) : pal::night(c);
    Image img{px.data(), p.w, p.h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D t = LoadTextureFromImage(img); // 픽셀은 GPU 로 복사된다
    SetTextureFilter(t, TEXTURE_FILTER_POINT);
    return t;
}

void unload(Spr& s) {
    if (s.tex.id) UnloadTexture(s.tex);
    s.tex = {};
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
    env_build(garden_x0(), gSurf);
    buildIcons();
    uploadAll();
}

void shutdown() { unloadAll(); }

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
    env_build(garden_x0(), gSurf);
    env_upload();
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
    env_draw_bed();
}

void draw(Sprite s, int x, int y, bool flip) { blit(gStatic[s], x, y, flip); }

void draw_on_ground(Sprite s, int x, int lift, bool flip) {
    const Spr& sp = gStatic[s];
    blit(sp, x, surface_y(x + sp.pix.w / 2) - sp.pix.h + 1 - lift, flip);
}

void draw_mossling(const MossLook& look, int x, int lift, bool flip) {
    int key = mossKey(look);
    auto it = gMoss.find(key);
    if (it == gMoss.end()) {
        Spr s;
        s.pix = makeMossling(look);
        s.tex = upload(s.pix, true); // 밤에도 모스링 색은 살린다 (Q9)
        it = gMoss.emplace(key, std::move(s)).first;
    }
    // 접지 그림자 (Q5): 발밑 이끼 윗면 2줄을 어둡게. 점프하면 작아진다
    int cx = x + S / 2, sy = surface_y(cx);
    int half = lift >= 3 ? 3 : 5;
    const Color dk = pal::themed(pal::mDk, gTheme), mid = pal::themed(pal::mMid, gTheme);
    Color sh = gNight ? pal::night(dk) : dk, sh2 = gNight ? pal::night(mid) : mid;
    DrawRectangle(cx - half, sy, half * 2, 1, sh);
    DrawRectangle(cx - half + 1, sy + 1, half * 2 - 2, 1, sh2);
    const Spr& sp = it->second;
    blit(sp, x, sy - sp.pix.h + 1 - lift, flip);
}

void draw_number(long long n, int x, int y) {
    if (n < 0) n = 0;
    char buf[24];
    int len = 0;
    do { buf[len++] = static_cast<char>('0' + n % 10); n /= 10; } while (n && len < 20);
    for (int i = 0; i < len; ++i) blit(gDigits[buf[len - 1 - i] - '0'], x + i * 4, y, false);
}

void draw_max(int x, int y) {
    for (int i = 0; i < 3; ++i) blit(gMax[i], x + i * 4, y, false);
}

void draw_dew_counter(long long dew) {
    // 받침 판 (Q7): 모서리를 깎은 어두운 판 위에 아이콘 + 숫자
    int digits = 1;
    for (long long v = dew; v >= 10; v /= 10) ++digits;
    int x = garden_x0() + 2, y = 1, w = 10 + digits * 4 + 1, h = 9;
    DrawRectangle(x + 1, y, w - 2, h, pal::panelEdge);
    DrawRectangle(x, y + 1, w, h - 2, pal::panelEdge);
    DrawRectangle(x + 1, y + 1, w - 2, h - 2, pal::panel);
    if (gMask)
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i) gMask[(y + j) * W + x + i] = 1;
    blit(gStatic[DEW], x + 1, y + 1, false);
    draw_number(dew, x + 8, y + 2);
}

void draw_icon(Icon ic, int cx, int cy) {
    if (ic < 0 || ic >= ICON_COUNT) return;
    const Spr& s = gIcons[ic];
    blit(s, cx - s.pix.w / 2, cy - s.pix.h / 2, false);
}

void draw_decor(int kind, int cellX, int tick, int lift, int shiftX, bool lit) {
    if (kind < 0 || kind >= 8) return;
    const Spr& s = gIcons[ICON_MUSH + kind];
    const int x = cellX + (16 - s.pix.w) / 2 + shiftX;
    const int y = surface_y(cellX + 8) - s.pix.h + 1 - lift;
    if (gNight && kind == 2 && lit) { // 작은 등불: 밤에 은은하게 빛난다 (기획안 5.3)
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
