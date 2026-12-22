// 모스링 12종 생김새 검사. 격자 데이터는 그대로 두고 그리기 규칙만 본다.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

#include "../src/art_internal.h"
#include "../src/moss_styles.h"
#include "../src/palette.h"

using namespace art;
using namespace art::detail;

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static bool samePix(const Pix& a, const Pix& b) {
    if (a.w != b.w || a.h != b.h || a.px.size() != b.px.size()) return false;
    for (size_t i = 0; i < a.px.size(); ++i)
        if (!pal::same(a.px[i], b.px[i])) return false;
    return true;
}

static bool isStyleColor(Color c, const MossStyle& st) {
    for (int i = 0; i < 4; ++i)
        if (pal::same(c, st.cap[i]) || pal::same(c, st.body[i]) || (st.acc[i].a != 0 && pal::same(c, st.acc[i])))
            return true;
    return pal::same(c, pal::eyeHi);
}

static bool overlapsEdge(const Pix& p, const MossStyle& st) {
    for (int y = 0; y < p.h; ++y)
        for (int x = 0; x < p.w; ++x)
            if ((y == 0 || x == 0 || x == p.w - 1) && isStyleColor(p.px[y * p.w + x], st)) return true;
    return false;
}

int main() {
    // a. 모든 조합: 알파 값, 가장자리 잘림, 뜬눈 개수
    for (int style = 0; style < kMossStyles; ++style) {
        bool ok = true;
        for (int sq = -1; sq <= 1; ++sq)
            for (int eyes = 0; eyes < 4; ++eyes)
                for (int foot = 0; foot < 3; ++foot)
                    for (int sway = 0; sway < 2; ++sway)
                        for (int look = -1; look <= 1; ++look) {
                            MossLook o;
                            o.v = style;
                            o.sq = sq;
                            o.eyes = eyes;
                            o.foot = foot;
                            o.sway = sway;
                            o.look = look;
                            Pix p = make_mossling(o);
                            if (p.w != kMossSize || p.h != kMossSize) {
                                ok = false;
                                continue;
                            }
                            int eyeCount = 0;
                            for (Color c : p.px) {
                                if (c.a != 0 && c.a != 255) ok = false;
                                if (pal::same(c, pal::eye)) ++eyeCount;
                            }
                            if (eyes == EYES_OPEN && eyeCount != 6) ok = false;
                            if (overlapsEdge(p, kStyles[style])) ok = false;
                        }
        if (!ok) std::printf("스타일 %d 알파/가장자리/눈 검사 실패\n", style);
        CHECK(ok);
    }

    // b. 기본 모습끼리 충분히 다른가
    for (int a = 0; a < kMossStyles; ++a)
        for (int b = a + 1; b < kMossStyles; ++b) {
            MossLook la;
            la.v = a;
            MossLook lb;
            lb.v = b;
            Pix pa = make_mossling(la), pb = make_mossling(lb);
            int diff = 0, sil = 0;
            for (size_t i = 0; i < pa.px.size(); ++i) {
                if (!pal::same(pa.px[i], pb.px[i])) ++diff;
                if ((pa.px[i].a != 0) != (pb.px[i].a != 0)) ++sil;
            }
            bool ok = diff >= 40 && sil >= 6;
            if (!ok) std::printf("스타일 %d/%d 차이 %d, 실루엣 %d\n", a, b, diff, sil);
            CHECK(ok);
        }

    // c. 캐시 키 고유성, 12 주기
    {
        std::set<int> keys;
        bool unique = true;
        for (int style = 0; style < kMossStyles; ++style)
            for (int sq = -1; sq <= 1; ++sq)
                for (int eyes = 0; eyes < 4; ++eyes)
                    for (int foot = 0; foot < 3; ++foot)
                        for (int sway = 0; sway < 2; ++sway)
                            for (int look = -1; look <= 1; ++look) {
                                MossLook o;
                                o.v = style;
                                o.sq = sq;
                                o.eyes = eyes;
                                o.foot = foot;
                                o.sway = sway;
                                o.look = look;
                                if (!keys.insert(moss_key(o)).second) unique = false;
                            }
        CHECK(unique);
        for (int style = 0; style < 4; ++style) { // 13~20번: 몸 색만 빌리고 머리 장식은 굽지 않는다
            MossLook o;
            o.v = style;
            const Pix full = make_mossling(o);
            o.sprout = false;
            CHECK(keys.insert(moss_key(o)).second);
            const Pix bare = make_mossling(o);
            int added = 0;
            for (size_t i = 0; i < bare.px.size(); ++i) added += bare.px[i].a && !full.px[i].a;
            CHECK(!samePix(full, bare) && added == 0);
        }
        MossLook z, zt;
        z.v = 0;
        zt.v = 12;
        CHECK(moss_key(z) == moss_key(zt));
        CHECK(samePix(make_mossling(z), make_mossling(zt)));
    }

    // d. 격자 행 길이
    for (int style = 0; style < kMossStyles; ++style) {
        if (kStyles[style].top[0] == nullptr) continue;
        bool ok = true;
        for (int r = 0; r < kTopRows; ++r) {
            const char* row = kStyles[style].top[r];
            if (!row || static_cast<int>(std::strlen(row)) != kMossSize) ok = false;
        }
        if (!ok) std::printf("스타일 %d 격자 행 길이 오류\n", style);
        CHECK(ok);
    }

    // e. 밤에도 두건 명암 순서가 뒤집히지 않고(빛나는 색과 우연히 같으면 뒤집힌다) 12종이 서로 다르다
    auto lum = [](Color c) { return c.r * 299 + c.g * 587 + c.b * 114; };
    for (const MossStyle& st : kStyles) {
        bool ok = true;
        for (int i = 0; i < 3; ++i)
            if (lum(st.cap[i]) <= lum(st.cap[i + 1]) || lum(pal::nightSoft(st.cap[i])) <= lum(pal::nightSoft(st.cap[i + 1])))
                ok = false;
        if (!ok) std::printf("스타일 %d 밤 명암 뒤집힘\n", static_cast<int>(&st - kStyles));
        CHECK(ok);
    }
    int nightMin = kMossSize * kMossSize;
    for (int a = 0; a < kMossStyles; ++a)
        for (int b = a + 1; b < kMossStyles; ++b) {
            MossLook la, lb;
            la.v = a;
            lb.v = b;
            Pix pa = make_mossling(la), pb = make_mossling(lb);
            int diff = 0;
            for (size_t i = 0; i < pa.px.size(); ++i) {
                Color x = pal::nightSoft(pa.px[i]), y = pal::nightSoft(pb.px[i]);
                if (std::abs(x.r - y.r) + std::abs(x.g - y.g) + std::abs(x.b - y.b) > 40) ++diff;
            }
            if (diff < nightMin) nightMin = diff;
        }
    std::printf("밤에 가장 비슷한 두 마리도 %d픽셀이 뚜렷이 다르다 (목표 40 이상)\n", nightMin);
    CHECK(nightMin >= 40);

    std::printf("moss_art: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
