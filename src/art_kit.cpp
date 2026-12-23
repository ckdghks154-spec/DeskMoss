// 꾸미기 키트 — 모스링 액세서리 10종 (kit.h 순서, 목·몸통). art.cpp 가 400줄에 가까워 따로 둔다.
// 텍스처는 처음 그릴 때 굽고, 낮·밤이 바뀌면 다시 올린다 (매 프레임 할당 없음).
#include "art.h"
#include "art_internal.h"
#include "kit.h"
#include "palette.h"

namespace art {
using namespace detail;
namespace {
// 각 줄 = 위에서 아래. 외곽선은 bake 가 바깥에 1px 두른다
const char* const kScarf[] = {"rRrRrRr", "....rr.", "....r.."};
const char* const kBow[] = {"bb.bb", "bbBbb", "bb.bb"};
const char* const kLei[] = {"f.c.f.c.f", ".c.f.c.f."};
const char* const kBell[] = {".y.", "yYy", "yyy"};
const char* const kBadge[] = {".y.", "yYy", ".y."};
const char* const kBag[] = {".ww.", "wWWw", "wwww"};
const char* const kCape[] = {"lLlLlLl", "lllllll", ".l.l.l."};
const char* const kPearl[] = {"p.p.p.p.p", ".p.p.p.p."};
const char* const kStripe[] = {"rbrbrbr", "....br.", "....r.."};
const char* const kHeart[] = {"h.h", "hHh", ".h."};

struct AccDef {
    const char* const* rows;
    int n;
    int dx; // 몸 가운데에서 가로 위치 (오른쪽 +). 배지·가방은 몸 옆
};
const AccDef kDefs[kAccCount] = {
    {kScarf, 3, 0}, {kBow, 3, 0}, {kLei, 2, 0}, {kBell, 3, 0}, {kBadge, 3, 4}, {kBag, 3, 5},
    {kCape, 3, 0},  {kPearl, 2, 0}, {kStripe, 3, 0}, {kHeart, 3, 4},
};
const Key kKeys[] = {
    {'r', pal::cap},  {'R', pal::capSh}, {'b', pal::water}, {'B', pal::waterOl}, {'f', pal::pet},
    {'c', pal::cen},  {'y', pal::coin},  {'Y', pal::coinHi}, {'w', pal::wood},    {'W', pal::woodHi},
    {'l', pal::mLi},  {'L', pal::mHi},   {'p', pal::glassHi}, {'h', pal::heart},   {'H', pal::pet},
};

Spr gAcc[kAccCount];
bool gBaked = false, gUploadedNight = false, gUploaded = false;

void ensure() {
    if (!gBaked) {
        for (int i = 0; i < kAccCount; ++i)
            gAcc[i].pix = bake(kDefs[i].rows, kDefs[i].n, kKeys, static_cast<int>(sizeof kKeys / sizeof kKeys[0]), pal::uiOl);
        gBaked = true;
    }
    if (gUploaded && gUploadedNight == night()) return;
    for (Spr& s : gAcc) {
        if (gUploaded) unload(s);
        s.tex = upload(s.pix, true); // 모스링처럼 밤에도 색을 살린다
    }
    gUploaded = true;
    gUploadedNight = night();
}
} // namespace

void draw_accessory(int acc, int mossX, int lift, bool flip) {
    if (acc < 0 || acc >= kAccCount) return;
    ensure();
    const Spr& s = gAcc[acc];
    // 목 높이 ≈ 땅에서 4px 위 (make_mossling: 20px 칸, 몸 타원 아래쪽). 위치는 추정 — 화면 확인 필요
    const int cx = mossX + 10 + (flip ? -kDefs[acc].dx : kDefs[acc].dx);
    const int neckY = surface_y(mossX + 10) - 4 - lift;
    blit(s, cx - s.pix.w / 2, neckY - s.pix.h / 2, flip);
}

void draw_accessory_icon(int acc, int cx, int cy) {
    if (acc < 0 || acc >= kAccCount) return;
    ensure();
    const Spr& s = gAcc[acc];
    blit(s, cx - s.pix.w / 2, cy - s.pix.h / 2, false);
}

void accessories_unload() {
    if (!gUploaded) return;
    for (Spr& s : gAcc) unload(s);
    gUploaded = false;
}
} // namespace art
