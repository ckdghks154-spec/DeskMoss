// 바닥 소품 배치(기본 소품 유지 + 사이에 피는 꽃) 순수 로직 테스트. 외부 라이브러리 없음
#include <cstdio>
#include <vector>

#include "../src/prop_layout.h"
#include "../src/art_internal.h"

namespace {
int gPass = 0, gFail = 0;

void check(bool ok, const char* expr, int line) {
    if (ok) ++gPass;
    else {
        ++gFail;
        std::printf("FAIL %d: %s\n", line, expr);
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

using art::PropSpot;
using art::Sprite;

constexpr int kWidths[17] = {64, 80, 96, 112, 128, 144, 160, 176,
                             192, 208, 224, 240, 256, 272, 288, 304, 320};
constexpr int kN = 17;

bool isFlower(Sprite k) {
    return k == art::FLOWER || k == art::DAISY || k == art::BUTTERCUP ||
           k == art::FORGET || k == art::TULIP || k == art::LAVENDER;
}

// 넓히기 전 원래 배치 루프를 그대로 옮긴 기준
std::vector<PropSpot> origBase(int x0) {
    std::vector<PropSpot> base;
    int x = art::W - 9 - static_cast<int>(art::detail::hash(art::W, 31) % 4);
    int i = 0;
    while (x >= x0 + 9) {
        uint32_t h = art::detail::hash(x, 31);
        int r = static_cast<int>(h % 100);
        PropSpot pr{art::TUFT_A, x, false};
        if (r < 38) pr = {art::TUFT_A, x, true};
        else if (r < 52) pr = {art::CLOVER, x, false};
        else if (r < 64) pr = {art::DAISY, x, false};
        else if (r < 72) pr = {art::PEBBLE, x, false};
        else if (r < 82) pr = {art::MUSH2, x, false};
        else if (r < 91) pr = {art::FLOWER, x, false};
        else pr = {art::FERN, x, false};
        if (i == 2 && pr.kind != art::FERN) pr = {art::FERN, x, false};
        base.push_back(pr);
        x -= 9 + static_cast<int>((h >> 8) % 9);
        ++i;
    }
    return base;
}

bool hasProp(const std::vector<PropSpot>& v, const PropSpot& p) {
    for (const PropSpot& q : v)
        if (q.x == p.x && q.kind == p.kind && q.sways == p.sways) return true;
    return false;
}

bool hasX(const std::vector<PropSpot>& v, int x) {
    for (const PropSpot& q : v)
        if (q.x == x) return true;
    return false;
}

int countFlowers(const std::vector<PropSpot>& v) {
    int n = 0;
    for (const PropSpot& p : v)
        if (isFlower(p.kind)) ++n;
    return n;
}

int flowerKinds(const std::vector<PropSpot>& v) {
    int mask = 0;
    const Sprite kinds[6] = {art::FLOWER, art::DAISY, art::BUTTERCUP,
                             art::FORGET, art::TULIP, art::LAVENDER};
    for (const PropSpot& p : v)
        for (int k = 0; k < 6; ++k)
            if (p.kind == kinds[k]) mask |= 1 << k;
    return mask;
}

int popcount(int v) {
    int n = 0;
    for (; v; v &= v - 1) ++n;
    return n;
}

void TestLayouts(std::vector<PropSpot> layouts[kN], std::vector<PropSpot> bases[kN]) {
    for (int k = 0; k < kN; ++k) {
        int x0 = art::W - kWidths[k];
        layouts[k] = art::layout_props(x0);
        bases[k] = origBase(x0);
    }
}

// a. 폭 w 의 모든 소품이 w+16 배치에도 같은 x·종류·흔들림으로 있다
void TestPreservedAcrossWidths(const std::vector<PropSpot> layouts[kN]) {
    for (int k = 0; k + 1 < kN; ++k) {
        bool ok = true;
        for (const PropSpot& p : layouts[k])
            if (!hasProp(layouts[k + 1], p)) ok = false;
        CHECK(ok);
    }
}

// b. x 중복 없음, x 범위는 x0+9 .. W-1
void TestXUniqueAndInRange(const std::vector<PropSpot> layouts[kN]) {
    for (int k = 0; k < kN; ++k) {
        int x0 = art::W - kWidths[k];
        bool ok = true;
        for (size_t i = 0; i < layouts[k].size(); ++i) {
            int x = layouts[k][i].x;
            if (x < x0 + 9 || x > art::W - 1) ok = false;
            for (size_t j = i + 1; j < layouts[k].size(); ++j)
                if (layouts[k][j].x == x) ok = false;
        }
        CHECK(ok);
    }
}

// c. 원래 소품은 모든 폭에서 그대로 있고, 폭 64 에는 꽃이 더 없음
void TestBaseOnlyAtSmallest(const std::vector<PropSpot> layouts[kN],
                            const std::vector<PropSpot> bases[kN]) {
    for (int k = 0; k < kN; ++k) {
        bool ok = true;
        for (const PropSpot& p : bases[k])
            if (!hasProp(layouts[k], p)) ok = false;
        CHECK(ok);
    }
    bool same = layouts[0].size() == bases[0].size();
    if (same)
        for (size_t i = 0; i < bases[0].size(); ++i)
            if (layouts[0][i].x != bases[0][i].x || layouts[0][i].kind != bases[0][i].kind ||
                layouts[0][i].sways != bases[0][i].sways)
                same = false;
    CHECK(same);
}

// d. 꽃은 줄지 않고 두 번 넓힐 때마다 한 송이 이상 늘며, 320 에서는 충분히 많고 여섯 종이 다 있다
void TestFlowerGrowth(const std::vector<PropSpot> layouts[kN],
                      const std::vector<PropSpot> bases[kN]) {
    int counts[kN];
    for (int k = 0; k < kN; ++k) counts[k] = countFlowers(layouts[k]);
    bool mono = true;
    for (int k = 1; k < kN; ++k)
        if (counts[k] < counts[k - 1] || (k > 1 && counts[k] <= counts[k - 2])) mono = false;
    CHECK(mono);
    int baseFlowers = countFlowers(bases[kN - 1]);
    int kinds = popcount(flowerKinds(layouts[kN - 1]));
    bool enough = counts[kN - 1] >= 3 * baseFlowers;
    bool diverse = kinds == 6;
    CHECK(enough);
    CHECK(diverse);
    if (!mono || !enough || !diverse) {
        std::printf("꽃 수(폭별):");
        for (int k = 0; k < kN; ++k) std::printf(" %d:%d", kWidths[k], counts[k]);
        std::printf(" / 320 기본 꽃 %d, 종류 %d\n", baseFlowers, kinds);
    }
}

// e. 잠금 폭보다 좁을 때는 그 종이 추가 꽃으로 나오지 않는다
void TestUnlock(const std::vector<PropSpot> layouts[kN],
                const std::vector<PropSpot> bases[kN]) {
    for (int k = 0; k < kN; ++k) {
        bool ok = true;
        for (const PropSpot& p : layouts[k]) {
            if (hasX(bases[k], p.x)) continue; // 기본 소품은 제외
            if (!isFlower(p.kind)) ok = false;
            if (kWidths[k] < art::flower_unlock_width(p.kind)) ok = false;
        }
        CHECK(ok);
    }
}

// f. 정원 안 어느 64px 창에도 소품이 2개 이상
void TestWindowCoverage(const std::vector<PropSpot> layouts[kN]) {
    for (int k = 0; k < kN; ++k) {
        int x0 = art::W - kWidths[k];
        bool ok = true;
        for (int s = x0; s <= art::W - 64; ++s) {
            int n = 0;
            for (const PropSpot& p : layouts[k])
                if (p.x >= s && p.x < s + 64) ++n;
            if (n < 2) ok = false;
        }
        CHECK(ok);
    }
}

// g. 추가 꽃은 이웃 소품과 1px 이상 떨어지고, 가장 넓은 정원도 윗면의 30% 이상은 비어 있다
void TestBreathingRoom(const std::vector<PropSpot> layouts[kN], const std::vector<PropSpot> bases[kN]) {
    for (int k = 0; k < kN; ++k) {
        const int x0 = art::W - kWidths[k];
        bool ok = true;
        bool used[art::W + 16] = {};
        for (const PropSpot& p : layouts[k]) {
            const int pr = p.x + art::prop_width(p.kind);
            for (int x = p.x; x < pr && x < art::W; ++x) used[x] = true;
            if (hasX(bases[k], p.x)) continue;
            for (const PropSpot& q : layouts[k])
                if (q.x != p.x && p.x <= q.x + art::prop_width(q.kind) && q.x <= pr) ok = false;
        }
        int empty = 0;
        for (int x = x0 + 9; x < art::W; ++x) empty += !used[x];
        CHECK(ok);
        CHECK(empty * 100 >= 30 * (kWidths[k] - 9));
    }
}

void TestNumbers() {
    bool unlock = art::flower_unlock_width(art::FLOWER) == 64 &&
                  art::flower_unlock_width(art::DAISY) == 64 &&
                  art::flower_unlock_width(art::BUTTERCUP) == 96 &&
                  art::flower_unlock_width(art::FORGET) == 144 &&
                  art::flower_unlock_width(art::TULIP) == 192 &&
                  art::flower_unlock_width(art::LAVENDER) == 240 &&
                  art::flower_unlock_width(art::FERN) == 0;
    CHECK(unlock);
    bool density = art::flower_density(64) == 0 && art::flower_density(320) == 100;
    int prev = 0;
    for (int w = 0; w <= 320; ++w) {
        int d = art::flower_density(w);
        if (d < prev) density = false;
        prev = d;
    }
    CHECK(density);
}
} // namespace

int main() {
    std::vector<PropSpot> layouts[kN], bases[kN];
    TestLayouts(layouts, bases);
    TestNumbers();
    TestPreservedAcrossWidths(layouts);
    TestXUniqueAndInRange(layouts);
    TestBaseOnlyAtSmallest(layouts, bases);
    TestFlowerGrowth(layouts, bases);
    TestUnlock(layouts, bases);
    TestWindowCoverage(layouts);
    TestBreathingRoom(layouts, bases);
    std::printf("props: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
