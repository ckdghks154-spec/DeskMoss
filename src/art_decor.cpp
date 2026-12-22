// 장식 8종 움직임: 프레임·곁들임 굽기와 그리기. 수치 시간표는 decor_anim.h.
#include "art.h"
#include "art_internal.h"
#include "decor_anim.h"
#include "decor_frames.h"
#include "palette.h"

namespace art {
using namespace detail;
namespace {

Spr gFrames[8][5];
Spr gFx[FX_S_COUNT];

const Key kMushKeys[] = {{'R', pal::cap}, {'r', pal::capSh}, {'S', pal::spot}, {'t', pal::stem}, {'T', pal::stemSh}};
const Key kPebbleKeys[] = {{'s', pal::stone}, {'S', pal::stoneSh}};
const Key kLanternKeys[] = {{'m', pal::metal}, {'M', pal::metalHi}, {'l', pal::lampSh}, {'L', pal::lamp},
                            {'W', pal::lampHi}};
const Key kPuddleKeys[] = {{'w', pal::water}, {'W', pal::waterHi}, {'g', pal::mLi}};
const Key kFernKeys[] = {{'h', pal::mHi}, {'l', pal::mLi}, {'m', pal::mMid}, {'d', pal::mDk}};
const Key kBenchKeys[] = {{'W', pal::woodHi}, {'w', pal::wood}, {'d', pal::woodSh}};
const Key kWindmillKeys[] = {{'B', pal::blade}, {'b', pal::bladeSh}, {'H', pal::cap}, {'W', pal::woodHi},
                             {'w', pal::wood}, {'d', pal::woodSh}};
const Key kGreenhouseKeys[] = {{'G', pal::glassHi}, {'g', pal::glass}, {'s', pal::glassSh}, {'F', pal::frame},
                               {'f', pal::frameSh}};

// 밤 온실: 유리를 어둡게 해 등불보다 튀지 않게 한다 (밤 변환 전 색)
const Key kGreenhouseNightKeys[] = {{'G', pal::glass}, {'g', pal::glassDim}, {'F', pal::frameSh}, {'f', pal::frameSh}};

const Key kBugKeys[] = {{'R', pal::cap}, {'k', pal::eye}};
const Key kBirdKeys[] = {{'b', pal::wood}, {'k', pal::eye}, {'y', pal::cen}, {'o', pal::pet}};
const Key kSporeKeys[] = {{'s', pal::cen}};
const Key kPuffKeys[] = {{'v', pal::glassHi}};

template <size_t N>
Pix bakeRows(const spr::Grid& g, const Key (&keys)[N], Color ol) {
    return bake(g.rows, g.n, keys, static_cast<int>(N), ol);
}

Pix bakeFx(int sprite) {
    switch (sprite) {
    case FX_S_BUG: return bake(spr::FX_BUG, kBugKeys, pal::muOl);
    case FX_S_BIRD: return bake(spr::FX_BIRD, kBirdKeys, pal::woodOl);
    case FX_S_BIRD_FLY_A: return bake(spr::FX_BIRD_FLY_A, kBirdKeys, pal::woodOl);
    case FX_S_BIRD_FLY_B: return bake(spr::FX_BIRD_FLY_B, kBirdKeys, pal::woodOl);
    case FX_S_BIRD_SLEEP_A: return bake(spr::FX_BIRD_SLEEP_A, kBirdKeys, pal::woodOl);
    case FX_S_BIRD_SLEEP_B: return bake(spr::FX_BIRD_SLEEP_B, kBirdKeys, pal::woodOl);
    case FX_S_SPORE: return bake(spr::FX_SPORE, kSporeKeys, kClear);
    case FX_S_PUFF_S: return bake(spr::FX_PUFF_S, kPuffKeys, kClear);
    case FX_S_PUFF_L: return bake(spr::FX_PUFF_L, kPuffKeys, pal::glass);
    default: return {};
    }
}
} // namespace

namespace detail {
Pix bake_decor(int kind, int frame) {
    if (kind < 0 || kind >= 8 || frame < 0 || frame >= spr::kDecorFrames[kind]) return {};
    const spr::Grid& g = spr::DECOR_FRAMES[kind][frame];
    switch (kind) {
    case DECOR_K_MUSH: return bakeRows(g, kMushKeys, pal::muOl);
    case DECOR_K_PEBBLE: return bakeRows(g, kPebbleKeys, pal::stOl);
    case DECOR_K_LANTERN: return bakeRows(g, kLanternKeys, pal::lampOl);
    case DECOR_K_PUDDLE: return bakeRows(g, kPuddleKeys, pal::mOl);
    case DECOR_K_FERN: return bakeRows(g, kFernKeys, pal::mOl);
    case DECOR_K_BENCH: return bakeRows(g, kBenchKeys, pal::woodOl);
    case DECOR_K_WINDMILL: return bakeRows(g, kWindmillKeys, pal::woodOl);
    case DECOR_K_GREENHOUSE: return bakeRows(g, kGreenhouseKeys, pal::frameOl);
    default: return {};
    }
}

void decor_build() {
    for (int k = 0; k < 8; ++k)
        for (int f = 0; f < spr::kDecorFrames[k]; ++f) gFrames[k][f].pix = bake_decor(k, f);
    for (int s = 0; s < FX_S_COUNT; ++s) gFx[s].pix = bakeFx(s);
}

void decor_upload() {
    for (int k = 0; k < 8; ++k)
        for (int f = 0; f < spr::kDecorFrames[k]; ++f) gFrames[k][f].tex = upload(gFrames[k][f].pix);
    if (night()) {
        Spr& s = gFrames[DECOR_K_GREENHOUSE][0];
        unload(s);
        s.tex = upload(bakeRows(spr::DECOR_FRAMES[DECOR_K_GREENHOUSE][0], kGreenhouseNightKeys, pal::frameOl));
    }
    for (Spr& s : gFx) s.tex = upload(s.pix);
}

void decor_unload() {
    for (int k = 0; k < 8; ++k)
        for (int f = 0; f < spr::kDecorFrames[k]; ++f) unload(gFrames[k][f]);
    for (Spr& s : gFx) unload(s);
}
} // namespace detail

void draw_decor(int kind, int cellX, int tick, int lift, int shiftX, bool lit) {
    if (kind < 0 || kind >= 8) return;
    const Spr& f0 = gFrames[kind][0];
    const int x = cellX + (16 - f0.pix.w) / 2 + shiftX;
    const int bottom = surface_y(cellX + 8) - lift;
    const int y0 = bottom - f0.pix.h + 1;
    const int t = decor_phase(tick, (W - cellX) / 16);
    if (night() && kind == DECOR_K_LANTERN && lit) { // 작은 등불: 밤에 은은하게 빛난다 (기획안 5.3)
        constexpr int kRays[10][2] = {{-6, 0}, {6, 0}, {-5, -4}, {5, -4}, {0, -6}, // 단계 1
                                      {-8, 0}, {8, 0}, {-7, -6}, {7, -6}, {0, -8}}; // 단계 2 에서 더 멀리
        for (int i = 0; i < decor_glow(t) * 5; ++i)
            DrawPixel(x + f0.pix.w / 2 + kRays[i][0], y0 + 4 + kRays[i][1], i < 5 ? pal::lamp : pal::lampSh);
    }
    DecorExtra fx[kMaxDecorExtra];
    const int n = decor_extra(kind, t, night(), fx);
    auto drawFx = [&](const DecorExtra& e) {
        if (e.sprite < 0 || e.sprite >= FX_S_COUNT) return;
        const Spr& sp = gFx[e.sprite];
        DrawTextureRec(sp.tex,
                       Rectangle{0, 0, static_cast<float>(e.flip ? -sp.pix.w : sp.pix.w), static_cast<float>(sp.pix.h)},
                       Vector2{static_cast<float>(x + e.x), static_cast<float>(y0 + e.y)}, WHITE);
    };
    for (int i = 0; i < n; ++i)
        if (fx[i].behind) drawFx(fx[i]);
    const bool off = kind == DECOR_K_LANTERN && !lit; // 꺼 둔 등불은 불꽃이 흔들리지 않는다
    const Spr& fs = gFrames[kind][off ? 0 : decor_frame(kind, t)];
    blit(fs, x, bottom - fs.pix.h + 1, false);
    for (int i = 0; i < n; ++i)
        if (!fx[i].behind) drawFx(fx[i]);
}
} // namespace art
