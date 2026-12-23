// 이끼 바닥 · 바닥 소품 · 나비·반딧불이. 품질 기준 docs/art/quality-bar.md 의 Q1~Q4·Q8·Q10.
#include <cmath>
#include <vector>

#include "art.h"
#include "art_internal.h"
#include "garden_grow.h"
#include "palette.h"
#include "prop_layout.h"

namespace art {
using namespace detail;
namespace {
Spr gBed;
int gTarget[W];
int gDrop[W];
int gGrowT = -1;
int gLo = 0, gHi = -1;
int* gSurfPtr = nullptr;

struct Prop {
    Sprite kind;
    int x;
    bool sways; // 풀포기: 바람에 따라 TUFT_A/B 번갈아
    bool fresh; // 이번 성장에서 새로 생긴 소품
};
std::vector<Prop> gProps;

// 윗면 높이: 긴 주기 부드러운 노이즈(언덕) + 짧은 혹. 반복 무늬가 없다 (Q2).
// roundRight: 화면 끝에 붙지 않았을 때 오른쪽 끝도 왼쪽처럼 둥근 언덕으로 닫는다 (잘린 그림처럼 보이지 않게).
int surfaceAt(int x, int x0, bool roundRight) {
    float big = noise1(x * 0.045f) * 3.2f;          // 22px 주기 언덕
    float small = noise1(x * 0.23f + 50) * 1.4f;     // 4px 혹
    int s = 35 + static_cast<int>(std::lround(big + small));
    int dx = x - x0;
    if (dx < 12) s += (12 - dx) * (12 - dx) / 14;    // 왼쪽 끝: 둥근 언덕 (Q3)
    if (roundRight) {
        int dr = (W - 1) - x;
        if (dr < 12) s += (12 - dr) * (12 - dr) / 14; // 오른쪽 끝: 같은 둥근 언덕
    }
    return s;
}

Pix makeBed(int x0, int* surf, bool roundRight) {
    Pix p;
    p.w = W;
    p.h = H;
    p.px.assign(W * H, kClear);
    for (int x = 0; x < W; ++x) surf[x] = H;
    for (int x = x0; x < W; ++x) surf[x] = surfaceAt(x, x0, roundRight);

    // 1) 뒤층: 앞 이끼 뒤로 삐죽 솟은 풀 실루엣 — 더 어둡고 차갑게 (Q1)
    // 군집으로 모이고(빈 곳도 있게), 높이는 노이즈로, 끝은 좌우로 기울게 — 울타리처럼 보이지 않게
    for (int x = x0 + 5; x < W; ++x) {
        float cluster = noise1(x * 0.11f + 9);
        if (cluster < 0.42f) continue;                 // 풀 없는 구간
        uint32_t h = hash(x, 7);
        if (h % 4 == 0) continue;                      // 포기 사이 틈
        int hb = 1 + static_cast<int>((cluster - 0.42f) * 9.0f) + static_cast<int>((h >> 8) % 2);
        if (hb > 6) hb = 6;
        int lean = static_cast<int>((h >> 12) % 3) - 1; // 끝이 -1/0/+1 기욺
        int base = surf[x];
        for (int k = 1; k <= hb; ++k) {
            int y = base - k;
            if (y < 0) break;
            int xx = (k == hb && hb >= 3) ? x + lean : x;
            if (xx < x0 || xx >= W) continue;
            p.px[y * W + xx] = k == hb ? pal::bkTip : pal::bk;
        }
    }
    // 2) 앞층 이끼: 깊이별 명암 + 군집 질감 (체커 디더 없음 — Q10)
    for (int x = x0; x < W; ++x) {
        int s = surf[x];
        for (int y = s; y < H; ++y) {
            int k = y - s;
            float n = noise2(x * 0.32f, y * 0.45f);
            Color c;
            if (k == 0) c = n > 0.55f ? pal::mHi : pal::mLi;                  // 빛 받는 윗면 (노랑 쪽)
            else if (k <= 2) c = n > 0.62f ? pal::mHi : n > 0.3f ? pal::mLi : pal::mMid;
            else if (k <= 5) c = n > 0.7f ? pal::mLi : n < 0.28f ? pal::mDk : pal::mMid;
            else if (k <= 8) c = n > 0.66f ? pal::mMid : pal::mDk;
            else {
                c = n > 0.72f ? pal::mDk : pal::mDeep;                          // 깊은 곳 (청록 쪽)
                if (hash(x, y) % 23 == 0) c = pal::soil;
                if (hash(x, y) % 61 == 0) c = pal::soilHi;
            }
            p.px[y * W + x] = c;
        }
    }
    outline(p, [](const Color*, int) { return pal::mOl; });
    return p;
}

// 성장 중 새 소품의 들림 높이, 아직 숨길 때는 -1
int prop_lift(const Prop& p) {
    return grow_hop(gGrowT, grow_delay(p.x + sprite_w(p.kind) / 2, gLo, gHi));
}

// 소품 배치: 정원 폭에 맞춰 결정적으로. 오른쪽 고정이라 넓혀도 기존 소품이 안 움직인다 (Q4)
void placeProps(int x0, const std::vector<Prop>& old, bool grow) {
    gProps.clear();
    for (const PropSpot& s : layout_props(x0)) {
        bool fresh = false;
        if (grow) {
            const Prop* prev = nullptr;
            for (const Prop& o : old)
                if (o.x == s.x) { prev = &o; break; }
            fresh = !prev || prev->fresh;
        }
        gProps.push_back(Prop{s.kind, s.x, s.sways, fresh});
    }
}
} // namespace

namespace detail {
void env_build(int x0, int* surf, bool grow, bool roundRight) {
    int old[W] = {};
    std::vector<Prop> oldProps;
    bool oldRunning = gGrowT >= 0;
    if (grow) {
        for (int x = 0; x < W; ++x) old[x] = surf[x];
        oldProps = gProps;
        for (Prop& p : oldProps) // 연달아 사도 이미 솟은 소품은 다시 숨기지 않는다
            p.fresh = oldRunning && p.fresh && prop_lift(p) < 0;
    }
    gSurfPtr = surf;
    gBed.pix = makeBed(x0, gTarget, roundRight);
    placeProps(x0, oldProps, grow);
    if (!grow) {
        for (int x = 0; x < W; ++x) {
            surf[x] = gTarget[x];
            gDrop[x] = 0;
        }
        gGrowT = -1;
        gLo = 0;
        gHi = -1;
        return;
    }
    for (int x = 0; x < W; ++x) gDrop[x] = 0;
    gLo = W;
    gHi = -1;
    for (int x = x0; x < W; ++x) {
        const int from = old[x] >= H ? H + 8 : old[x]; // 새 땅은 뒤 풀까지 화면 밖에서 시작
        gDrop[x] = from - gTarget[x];
        if (gDrop[x] != 0) {
            if (gHi < 0) gLo = x;
            gHi = x;
        }
    }
    if (x0 > 0) gDrop[x0 - 1] = gDrop[x0]; // 외곽선 열은 옆 이끼와 같이 오른다
    if (gHi < 0) {
        for (int x = 0; x < W; ++x) surf[x] = gTarget[x];
        gGrowT = -1;
        return;
    }
    for (int x = 0; x < W; ++x) surf[x] = gTarget[x] + gDrop[x];
    gGrowT = 0;
}
void env_upload() { gBed.tex = upload(gBed.pix); }
void env_unload() { unload(gBed); }
void env_draw_bed() {
    if (gGrowT < 0 || !gSurfPtr) {
        blit(gBed, 0, 0, false);
        return;
    }
    uint8_t* mask = mask_buf();
    for (int x = 0; x < W; ++x) {
        int shift = gSurfPtr[x] - gTarget[x];
        DrawTextureRec(gBed.tex, Rectangle{static_cast<float>(x), 0, 1, static_cast<float>(H)},
                       Vector2{static_cast<float>(x), static_cast<float>(shift)}, WHITE);
        if (!mask) continue;
        for (int y = 0; y < H; ++y) {
            int Y = y + shift;
            if (Y < 0 || Y >= H) continue;
            if (gBed.pix.px[y * W + x].a) mask[Y * W + x] = 1;
        }
    }
}
} // namespace detail

void grow_tick() {
    if (gGrowT < 0 || !gSurfPtr) return;
    ++gGrowT;
    if (gGrowT >= kGrowTicks) {
        for (int x = 0; x < W; ++x) gSurfPtr[x] = gTarget[x];
        gGrowT = -1;
        return;
    }
    for (int x = gLo > 0 ? gLo - 1 : 0; x <= gHi; ++x) { // gLo - 1 은 외곽선 열
        int delay = grow_delay(x < gLo ? gLo : x, gLo, gHi);
        gSurfPtr[x] = gTarget[x] + grow_offset(gGrowT, delay, gDrop[x]);
    }
}

void draw_props(int tick) {
    for (const Prop& p : gProps) {
        Sprite s = p.kind;
        if (p.sways && ((tick / 4 + p.x / 7) % 3 == 0)) s = TUFT_B; // 바람 (Q8)
        int lift = gGrowT >= 0 && p.fresh ? prop_lift(p) : 0;
        if (lift >= 0) draw_on_ground(s, p.x, lift);
    }
}

void draw_sparkle(int x, int y, int age) {
    if (age < 0 || age > 3) return;
    int d = age + 1;
    static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
    for (int i = 0; i < 4; ++i) {
        int X = x + dx[i] * d, Y = y + dy[i] * d;
        if (X >= 0 && X < W && Y >= 0 && Y < H) DrawPixel(X, Y, ((i + age) & 1) ? pal::dew : pal::eyeHi);
    }
}

void draw_ambient(int tick) {
    int x0 = garden_x0(), span = W - x0;
    if (!night()) {
        // 나비 2마리가 정원 위를 천천히 오간다 (Q8)
        int count = span >= 120 ? 2 : 1;
        for (int b = 0; b < count; ++b) {
            float t = tick * 0.35f + b * 37.0f;
            int bx = x0 + 6 + static_cast<int>((std::sin(t * 0.07f + b) * 0.5f + 0.5f) * (span - 18));
            int by = 10 + static_cast<int>(std::lround(std::sin(t * 0.5f) * 4 + std::sin(t * 0.13f + b) * 3));
            draw(((tick + b) % 2) ? BFLY_A : BFLY_B, bx, by);
        }
        return;
    }
    // 밤: 반딧불이
    for (int f = 0; f < 6; ++f) {
        if ((tick + f * 3) % 10 >= 7) continue;
        int X = static_cast<int>(std::lround(x0 + 22 + f * (span - 30) / 6.0 + 5 * std::sin(tick * 0.3 + f)));
        int Y = static_cast<int>(std::lround(16 + 7 * std::sin(tick * 0.2 + f * 2)));
        if (X >= x0 && X < W && Y >= 0 && Y < H) DrawPixel(X, Y, pal::fly);
    }
}
} // namespace art
