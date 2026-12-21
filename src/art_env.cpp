// 이끼 바닥 · 바닥 소품 · 나비·반딧불이. 품질 기준 docs/art/quality-bar.md 의 Q1~Q4·Q8·Q10.
#include <cmath>
#include <vector>

#include "art.h"
#include "art_internal.h"
#include "palette.h"

namespace art {
using namespace detail;
namespace {
Spr gBed;

struct Prop {
    Sprite kind;
    int x;
    bool sways; // 풀포기: 바람에 따라 TUFT_A/B 번갈아
};
std::vector<Prop> gProps;

// 윗면 높이: 긴 주기 부드러운 노이즈(언덕) + 짧은 혹. 반복 무늬가 없다 (Q2)
int surfaceAt(int x, int x0) {
    float big = noise1(x * 0.045f) * 3.2f;          // 22px 주기 언덕
    float small = noise1(x * 0.23f + 50) * 1.4f;     // 4px 혹
    int s = 35 + static_cast<int>(std::lround(big + small));
    int dx = x - x0;
    if (dx < 12) s += (12 - dx) * (12 - dx) / 14;    // 왼쪽 끝: 둥근 언덕 (Q3)
    return s;
}

Pix makeBed(int x0, int* surf) {
    Pix p;
    p.w = W;
    p.h = H;
    p.px.assign(W * H, kClear);
    for (int x = 0; x < W; ++x) surf[x] = H;
    for (int x = x0; x < W; ++x) surf[x] = surfaceAt(x, x0);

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

// 소품 배치: 정원 폭에 맞춰 결정적으로. 64px 마다 2개 이상, 높이 3단계 (Q4)
void placeProps(int x0) {
    gProps.clear();
    int x = x0 + 9;
    int i = 0;
    while (x < W - 6) {
        uint32_t h = hash(x, 31);
        int r = static_cast<int>(h % 100);
        Prop pr{TUFT_A, x, false};
        if (r < 38) pr = {TUFT_A, x, true};       // 낮음 (4~5px)
        else if (r < 52) pr = {CLOVER, x, false};
        else if (r < 64) pr = {DAISY, x, false};  // 중간 (5~7px)
        else if (r < 72) pr = {PEBBLE, x, false};
        else if (r < 82) pr = {MUSH2, x, false};
        else if (r < 91) pr = {FLOWER, x, false}; // 중간 (8px)
        else pr = {FERN, x, false};               // 높음 (11px)
        if (i == 2 && pr.kind != FERN) pr = {FERN, x, false}; // 좁은 정원에도 키 큰 것 하나
        gProps.push_back(pr);
        x += 9 + static_cast<int>((h >> 8) % 9);  // 9~17px 간격
        ++i;
    }
}
} // namespace

namespace detail {
void env_build(int x0, int* surf) {
    gBed.pix = makeBed(x0, surf);
    placeProps(x0);
}
void env_upload() { gBed.tex = upload(gBed.pix); }
void env_unload() { unload(gBed); }
void env_draw_bed() { blit(gBed, 0, 0, false); }
} // namespace detail

void draw_props(int tick) {
    for (const Prop& p : gProps) {
        Sprite s = p.kind;
        if (p.sways && ((tick / 4 + p.x / 7) % 3 == 0)) s = TUFT_B; // 바람 (Q8)
        draw_on_ground(s, p.x);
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
