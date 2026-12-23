#pragma once
// art.cpp · art_env.cpp · art_ui.cpp · art_kit.cpp · art_species.cpp 가 함께 쓰는 내부 도구. 다른 곳에서 include 하지 않는다.
#include <cstdint>
#include <cstring>
#include <vector>

#include "art.h"
#include "raylib.h"

namespace art::detail {

struct Pix {
    int w = 0, h = 0;
    std::vector<Color> px; // a == 0 이면 투명
};

struct Spr {
    Pix pix;
    Texture2D tex{};
};

constexpr Color kClear{0, 0, 0, 0};
constexpr int kMossSize = 20;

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

// 문자열 격자 굽기: rows[i] 의 각 글자를 keys 에서 찾아 칠하고 바깥 외곽선을 넣는다
struct Key {
    char ch;
    Color c;
};
Pix bake(const char* const* rows, int n, const Key* keys, int nk, Color ol);
template <size_t N, size_t M> Pix bake(const char* const (&rows)[N], const Key (&keys)[M], Color ol) {
    return bake(rows, static_cast<int>(N), keys, static_cast<int>(M), ol);
}

bool night();
uint8_t* mask(); // 지금 장면의 클릭 마스크 (W*H, 없으면 nullptr)
void ui_unload(); // art_ui.cpp 숫자 텍스처 해제 (shutdown)
Texture2D upload(const Pix& p, bool softNight = false); // 밤이면 밤 색으로 바꿔 GPU 로
Texture2D upload_ui(const Pix& p);                      // 화면 UI: 밤·테마와 상관없이 원래 색
void blit(const Spr& s, int x, int y, bool flip, Color tint = WHITE);         // 그리기 + 클릭 마스크
void unload(Spr& s);
int sprite_w(Sprite s);
uint8_t* mask_buf();

// 결정적 해시·값 노이즈 (같은 x 면 같은 결과 — 스냅샷 재현성)
inline uint32_t hash(int x, int y = 0) {
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
inline float hash01(int x, int y = 0) { return (hash(x, y) & 0xffff) / 65535.0f; }
float noise1(float x);           // 0~1, 부드러운 1차원 노이즈
float noise2(float x, float y);  // 0~1, 2차원

// art_moss.cpp
Pix make_mossling(const MossLook& o);
int moss_key(const MossLook& o);

// art_env.cpp
void env_build(int gardenX0, int* surf, bool grow, bool roundRight); // 이끼 바닥(뒤 풀 + 앞 이끼) + 소품 배치
void env_upload();
void env_unload();
void env_draw_bed();

// art_decor.cpp
Pix bake_decor(int kind, int frame);
void decor_build();
void decor_upload();
void decor_unload();
} // namespace art::detail
