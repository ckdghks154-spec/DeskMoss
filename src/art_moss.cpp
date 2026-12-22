// 모스링 12종 생성. raylib 그리기 함수를 부르지 않아 테스트에서 혼자 링크한다.
#include <cmath>
#include <vector>

#include "art_internal.h"
#include "moss_styles.h"
#include "palette.h"

namespace art::detail {
namespace {
const float kFringe[kMossSize] = {0, 0, 0, .2f, .5f, .3f, .6f, .4f, .7f, .5f, .5f, .7f, .4f, .6f, .3f, .5f, .2f, 0, 0, 0};

bool isMossColor(Color c, const MossStyle& st) {
    for (int i = 0; i < 4; ++i)
        if (pal::same(c, st.cap[i]) || (st.acc[i].a != 0 && pal::same(c, st.acc[i]))) return true;
    return pal::same(c, pal::eyeHi);
}

int wrapStyle(int v) {
    v %= kMossStyles;
    return v < 0 ? v + kMossStyles : v;
}
} // namespace

Pix make_mossling(const MossLook& o) {
    const MossStyle& st = kStyles[wrapStyle(o.v)];
    Pix p;
    p.w = p.h = kMossSize;
    p.px.assign(kMossSize * kMossSize, kClear);
    float rx = 6 + 0.55f * o.sq, ry = 5.2f - 0.55f * o.sq, cx = 9.5f, cy = 17 - ry;
    auto P = [&](int x, int y, Color c) {
        if (x < 0 || y < 0 || x >= kMossSize || y >= kMossSize) return;
        p.px[y * kMossSize + x] = c;
    };
    for (int y = 0; y < kMossSize; ++y)
        for (int x = 0; x < kMossSize; ++x) {
            float nx = (x + .5f - cx) / rx, ny = (y + .5f - cy) / ry;
            float r = std::sqrt(nx * nx + ny * ny), a = std::atan2(ny, nx);
            if (r > 1 + (ny < 0 ? 0.09f * std::sin(a * 7 + 1) : 0)) continue;
            float dl = nx * 0.55f + ny * 0.75f;
            if (st.hood && (ny < -0.25f + kFringe[x] * 0.5f || (std::fabs(nx) > 0.78f && ny < 0.45f))) {
                Color c = dl < -0.6f ? st.cap[0] : dl < -0.1f ? st.cap[1] : dl < 0.45f ? st.cap[2] : st.cap[3];
                if (pal::same(c, st.cap[2]) && (x * 3 + y * 5) % 7 == 0) c = st.cap[3];
                if (pal::same(c, st.cap[1]) && (x + y * 2) % 5 == 0) c = st.cap[0];
                P(x, y, c);
            } else {
                Color c = dl < -0.1f ? st.body[0] : dl < 0.25f ? st.body[1] : dl < 0.75f ? st.body[2] : st.body[3];
                P(x, y, c);
            }
        }
    int top = 0;
    while (top < kMossSize && !p.px[top * kMossSize + 9].a) ++top;
    if (!o.sprout) {
        // 머리 장식은 art_species.cpp 가 얹는다
    } else if (st.top[0] == nullptr) {
        int s = o.sway;
        P(9, top - 1, st.cap[2]); P(9, top - 2, st.cap[2]); P(9, top - 3, st.cap[3]);
        P(8, top - 2, st.cap[1]); P(8, top - 3, st.cap[1]); P(7, top - 3 - s, st.cap[0]);
        P(10, top - 3 + s, st.cap[1]); P(10, top - 4 + s, st.cap[1]); P(11, top - 4 + s, st.cap[0]);
    } else {
        for (int r = 0; r < kTopRows; ++r) {
            if (!st.top[r]) continue;
            for (int c = 0; c < kMossSize && st.top[r][c] != '\0'; ++c) {
                char ch = st.top[r][c];
                Color col;
                if (ch >= '0' && ch <= '3') col = st.cap[ch - '0'];
                else if (ch >= 'a' && ch <= 'd') col = st.acc[ch - 'a'];
                else if (ch == 'W') col = pal::eyeHi;
                else continue;
                P(c + (r < st.swayRows ? o.sway : 0), top - 4 + r, col);
            }
        }
    }

    int ey = 0;
    while (ey < kMossSize) {
        float ny = (ey + .5f - cy) / ry;
        if (ny >= -0.25f + kFringe[9] * 0.5f) break;
        ++ey;
    }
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
    if (o.foot != 1) { P(7, 17, st.body[2]); P(8, 17, st.body[3]); }
    if (o.foot != 2) { P(11, 17, st.body[3]); P(12, 17, st.body[2]); }

    Color capOl = pal::darken(st.cap[3], 0.42f);
    outline(p, [capOl, &st](const Color* nb, int n) {
        for (int i = 0; i < n; ++i)
            if (!isMossColor(nb[i], st)) return st.bodyOl;
        return capOl;
    });
    return p;
}

int moss_key(const MossLook& o) {
    return wrapStyle(o.v) | ((o.sq + 1) << 4) | (o.eyes << 6) | (o.foot << 8) | (o.sway << 10) |
           ((o.look + 1) << 11) | (o.sprout ? 0 : 1 << 13);
}
} // namespace art::detail
