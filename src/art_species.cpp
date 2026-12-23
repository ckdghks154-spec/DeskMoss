// 모스링 종류별 외형 (docs/design/mossling-gacha-growth.md).
// 일반 1~12번은 몸과 머리 장식을 한 번에 굽는다(moss_styles.h). 13~20번 = 공통 몸 + 머리 장식(여기).
// 희귀·전설·히든은 '완전히 다른 외형' 아트가 나오기 전까지 임시 표식(머리 위 반짝임)만 단다.
#include <initializer_list>

#include "art.h"
#include "art_internal.h"
#include "creature_sprites.h"
#include "gacha.h"
#include "palette.h"

namespace art {
using namespace detail;
namespace {
constexpr Color kViolet = pal::rgb(0xb9a3e8), kVioletSh = pal::rgb(0x8e74c9), kMint = pal::rgb(0xd6f2df),
                kMintSh = pal::rgb(0x9fd4b2), kBrown = pal::rgb(0x3a2e28), kWing = pal::rgb(0xe8f6ff),
                kPuff = pal::rgb(0xf4f4ea), kGrey = pal::rgb(0xb9c2cc);

// 글자 → 색. 이끼 계열은 pal::moss (색 테마에 안 바뀌는 쪽)를 쓴다
const Key kKeys[] = {
    {'G', pal::moss[0][0]}, {'g', pal::moss[0][1]}, {'d', pal::moss[0][2]}, {'D', pal::moss[0][3]},
    {'O', pal::moss[1][0]}, {'o', pal::moss[1][1]}, {'q', pal::moss[1][2]}, {'Q', pal::moss[1][3]},
    {'T', pal::moss[2][0]}, {'t', pal::moss[2][1]}, {'u', pal::moss[2][2]},
    {'P', pal::moss[3][0]}, {'p', pal::moss[3][1]}, {'k', pal::moss[3][2]},
    {'r', pal::cap},        {'R', pal::capSh},       {'s', pal::spot},
    {'w', pal::wood},       {'W', pal::woodHi},      {'x', pal::woodSh},
    {'v', kViolet},         {'V', kVioletSh},        {'m', kMint},         {'M', kMintSh},
    {'y', pal::coin},       {'Y', pal::coinHi},      {'n', kBrown},        {'e', kWing},
    {'b', pal::water},      {'H', pal::waterHi},     {'c', pal::cen},      {'f', kPuff},
    {'z', kGrey},
};

// 머리 장식: 마지막 줄이 몸 윗면에 1px 겹친다
const char* const k13[] = {".GG.GG.", "GggGggG", ".GGdGG.", "GggGggG", ".GG.GG.", "...d..."}; // 클로버
const char* const k14[] = {".y.y.y.", "yyYYYyy", "yYxxxYy", "yYxxxYy", "yyYYYyy", ".y.y.y.", "...d..."}; // 해바라기
const char* const k15[] = {"..d..", ".xwx.", "xwxwx", "wxwxw", "xwxwx", ".xwx.", "..x.."}; // 솔방울
const char* const k16[] = {"....fP", "...fPf", "..fPf.", ".fPf..", "fPf...", "x....."}; // 깃털
const char* const k17[] = {"...d.", "..d.d", ".d..d", "rR.rR"};                   // 체리
const char* const k18[] = {".f.f.f.", "fzfzfzf", ".fzfzf.", "fzfffzf", ".f.d.f.", "...d..."}; // 민들레
const char* const k19[] = {"..p..", ".pkp.", "..d..", "d.d.d", "ddddd", "..d.."}; // 선인장
const char* const k20[] = {".wWw.", "wxWxw", "wWxWw", ".www."};                   // 달팽이

struct Head {
    const char* const* rows;
    int n;
};
constexpr int kFirstHead = kMossStyles, kHeadCount = gacha::kCommon - kFirstHead;
const Head kHeads[kHeadCount] = {
    {k13, 6}, {k14, 7}, {k15, 7}, {k16, 6}, {k17, 4}, {k18, 6}, {k19, 6}, {k20, 4},
};

// 임시 등급 표식 (아트 대기): 희귀 청록 마름모 · 전설 금별 · 히든 흰 반짝임
const char* const kMarkRare[] = {".t.", "tTt", ".t."};
const char* const kMarkLegend[] = {"..y..", ".yYy.", "yyYyy", ".y.y."};
const char* const kMarkHidden[] = {"f.f", ".f.", "f.f"};

// 함께 자라기 표시 (발밑, 몸 뒤쪽): 1 새잎 · 2 꽃
const char* const kGrowLeaf[] = {".G", "Gg", ".d"};
const char* const kGrowFlower[] = {".P.", "PcP", ".d."};

Spr gHead[kHeadCount], gMark[3], gGrow[2];
bool gBaked = false, gUploaded = false, gUploadedNight = false;

void ensure() {
    constexpr int nk = static_cast<int>(sizeof kKeys / sizeof kKeys[0]);
    if (!gBaked) {
        for (int i = 0; i < kHeadCount; ++i) gHead[i].pix = bake(kHeads[i].rows, kHeads[i].n, kKeys, nk, pal::bOl);
        gMark[0].pix = bake(kMarkRare, 3, kKeys, nk, pal::uiOl);
        gMark[1].pix = bake(kMarkLegend, 4, kKeys, nk, pal::uiOl);
        gMark[2].pix = bake(kMarkHidden, 3, kKeys, nk, pal::uiOl);
        gGrow[0].pix = bake(kGrowLeaf, 3, kKeys, nk, pal::bOl);
        gGrow[1].pix = bake(kGrowFlower, 3, kKeys, nk, pal::bOl);
        gBaked = true;
    }
    if (gUploaded && gUploadedNight == night()) return;
    for (Spr* arr : {gHead, gMark, gGrow}) {
        const int n = arr == gHead ? kHeadCount : (arr == gMark ? 3 : 2);
        for (int i = 0; i < n; ++i) {
            if (gUploaded) unload(arr[i]);
            arr[i].tex = upload(arr[i].pix, true);
        }
    }
    gUploaded = true;
    gUploadedNight = night();
}
} // namespace

bool species_has_head(int species) { return species >= kFirstHead && species < gacha::kCommon; }

void draw_species_head(int species, int mossX, int lift, int sq, bool flip, int tick) {
    if (species < 0 || species >= gacha::kSpecies) return;
    ensure();
    // 몸 윗면 ≈ 땅에서 12px 위, 눌리면(sq=1) 1px 낮아진다 (make_mossling 의 몸 타원)
    const int cx = mossX + 10, bodyTop = surface_y(cx) - 12 - lift + sq;
    if (species_has_head(species)) {
        const Spr& s = gHead[species - kFirstHead];
        blit(s, cx - s.pix.w / 2, bodyTop - s.pix.h + 2, flip);
        return;
    }
    (void)tick; // 희귀 이상은 몸 전체가 다른 그림(draw_creature)이라 머리 표식이 없다
}

void draw_growth(int stage, int mossX, bool flip) {
    if (stage <= 0 || stage > 2) return;
    ensure();
    const Spr& s = gGrow[stage - 1];
    const int x = mossX + 10 + (flip ? 6 : -6) - s.pix.w / 2; // 걷는 방향의 뒤쪽 발치
    blit(s, x, surface_y(mossX + 10) - s.pix.h + 1, false);
}

namespace {
// 등급 색: 일반 연두 · 희귀 청록 · 전설 금 · 히든 흰빛 (틱마다 무지개로 바뀜)
Color tier_color(int tier, int tick) {
    static constexpr Color kRainbow[4] = {pal::rgb(0xff9ac2), pal::rgb(0xffe08a), pal::rgb(0x9cf07a), pal::rgb(0x8fdcf7)};
    switch (tier) {
    case gacha::Rare: return pal::moss[2][1];
    case gacha::Legend: return pal::coinHi;
    case gacha::Hidden: return kRainbow[(tick / 2) % 4];
    default: return pal::check;
    }
}
} // namespace

void draw_reveal(int mossX, int age, int tier, int tick) {
    const int cx = mossX + 10, ground = surface_y(cx);
    if (age < 6) { // 씨앗: 위에서 떨어진다 (갈색 2×3 + 새싹 점)
        const int y = 2 + (ground - 6) * age / 5;
        DrawRectangle(cx - 1, y, 2, 3, pal::woodSh);
        DrawPixel(cx, y - 1, pal::moss[0][1]);
        return;
    }
    const int k = age - 6, r = 2 + k * 2; // 터짐: 8방향 점이 퍼진다, 전설·히든은 점이 두 겹
    const Color c = tier_color(tier, tick);
    static constexpr int kDir[8][2] = {{1, 0}, {-1, 0}, {0, -1}, {1, -1}, {-1, -1}, {2, -1}, {-2, -1}, {0, -2}};
    for (const auto& d : kDir) {
        DrawPixel(cx + d[0] * r / 2, ground - 6 + d[1] * r / 2, c);
        if (tier >= gacha::Legend) DrawPixel(cx + d[0] * r, ground - 6 + d[1] * r, c);
    }
}

void draw_shine(int age, int tier) {
    const int x0 = garden_x0(), span = W - x0;
    const int x = x0 + span * age / 16;
    Color c = tier_color(tier, age);
    c.a = 90;
    DrawRectangle(x, 0, 3, H, c);
    c.a = 40;
    DrawRectangle(x - 3, 0, 3, H, c);
}

void draw_badge(bool isNew, int stars, int mossX, int lift) {
    const int cx = mossX + 10, y = surface_y(cx) - 28 - lift;
    if (isNew) {
        draw_new(cx - 5, y);
        return;
    }
    ensure();
    const Spr& star = gMark[1]; // 금별
    blit(star, cx - 6, y - 1, false);
    draw_number(stars, cx + 1, y);
}

void draw_star_aura(int stars, int mossX, int lift, int tick) {
    if (stars < 2) return;
    const int cx = mossX + 10, cy = surface_y(cx) - 10 - lift;
    if (stars == 2) { // 가끔 머리 옆에 한 점
        if (tick % 32 < 4) DrawPixel(cx + 7, cy - 5, pal::coinHi);
        return;
    }
    static constexpr int kOrbit[8][2] = {{9, 0}, {6, -6}, {0, -9}, {-6, -6}, {-9, 0}, {-6, 5}, {0, 7}, {6, 5}};
    for (int k = 0; k < 3; ++k) { // ★3: 세 점이 몸 둘레를 돈다
        const auto& p = kOrbit[(tick / 3 + k * 3) % 8];
        DrawPixel(cx + p[0], cy + p[1], k == 0 ? pal::coinHi : pal::coin);
    }
}

void draw_tier_aura(int tier, int mossX, int lift, int tick, bool back) {
    if (tier < 1) return;
    const int cx = mossX + 10, ground = surface_y(cx), cy = ground - 9 - lift;
    if (tier == 1) { // 희귀: 가끔 몸 옆에 청록 반짝
        if (!back && tick % 32 < 4) {
            DrawPixel(cx - 8, cy - 4, pal::waterHi);
            if (tick % 32 < 2) { DrawPixel(cx - 9, cy - 4, pal::water); DrawPixel(cx - 7, cy - 4, pal::water); }
        }
        return;
    }
    static const Color kPrism[6] = {pal::heart, pal::coinHi, pal::check, pal::waterHi, pal::lav, pal::cap};
    auto prism = [&](int k) { return kPrism[((k % 6) + 6) % 6]; };
    if (back) { // 발밑 빛 두 줄 — 반투명은 투명 창에서 안 보이므로 촘촘한 점으로 찍는다
        for (int dx = -9; dx <= 9; ++dx) {
            const int ph = (tick / 2 + dx + 32) % 6;
            if (ph == 5) continue;
            const Color c = tier == 2 ? (ph < 2 ? pal::coinHi : pal::coin) : prism(tick / 3 + dx);
            if (dx % 2 == 0 || ph < 2) DrawPixel(cx + dx, ground + 1, c);
            if (dx > -7 && dx < 7 && (dx + tick / 3) % 3 == 0) DrawPixel(cx + dx, ground, c);
        }
        return;
    }
    // 머리 위 표식: 전설 = 금빛 별, 히든 = 무지개 마름모. 둥실거리고 가끔 크게 반짝인다
    const int my = cy - 15 + ((tick / 6) % 2), flash = tick % 40 < 4;
    const Color core = tier == 2 ? pal::coinHi : prism(tick / 4), arm = tier == 2 ? pal::coin : prism(tick / 4 + 2);
    DrawPixel(cx, my, core);
    DrawPixel(cx - 1, my, arm); DrawPixel(cx + 1, my, arm); DrawPixel(cx, my - 1, arm); DrawPixel(cx, my + 1, arm);
    if (tier == 3) { DrawPixel(cx - 1, my - 1, prism(tick / 4 + 4)); DrawPixel(cx + 1, my + 1, prism(tick / 4 + 4)); }
    if (flash) { DrawPixel(cx - 2, my, core); DrawPixel(cx + 2, my, core); DrawPixel(cx, my - 2, core); DrawPixel(cx, my + 2, core); }
    if (tier == 2) { // 전설: 금빛 불티 네 개가 피어오른다
        for (int k = 0; k < 4; ++k) {
            const int t = (tick + k * 5) % 20;
            const int x = cx - 8 + k * 5 + ((t / 4) % 2), y = cy + 4 - t;
            if (t < 16) DrawPixel(x, y, t < 8 ? pal::coinHi : pal::coin);
        }
        return;
    }
    // 히든: 무지개 빛 점 여섯 개가 몸 둘레를 돈다 (색도 돈다)
    static constexpr int kOrbit[12][2] = {{11, 0}, {10, -4}, {6, -8}, {0, -10}, {-6, -8}, {-10, -4},
                                          {-11, 0}, {-10, 3}, {-6, 6}, {0, 7}, {6, 6}, {10, 3}};
    for (int k = 0; k < 6; ++k) {
        const auto& p = kOrbit[(tick / 2 + k * 2) % 12];
        DrawPixel(cx + p[0], cy + p[1], prism(tick / 4 + k));
    }
}

namespace {
// 희귀·전설·히든 몸 (tools/creatures/creatures.py → creature_sprites.h): 종류마다 [서기·걷기] × [뜬 눈·감은 눈]
Spr gCreature[creature::kCount][4];
bool gCrBaked = false, gCrUploaded = false, gCrNight = false;

Pix bake_creature(const creature::Def& d, bool walk, bool lid) {
    Key keys[24];
    int n = 0;
    for (int i = 0; i < d.nkeys && n < 23; ++i) keys[n++] = Key{d.keys[i].ch, pal::rgb(d.keys[i].rgb)};
    keys[n++] = Key{'e', pal::rgb(lid ? creature::kLid : creature::kEye)};
    return bake(walk ? d.b : d.a, d.rows, keys, n, pal::bOl);
}

void ensure_creatures() {
    if (!gCrBaked) {
        for (int i = 0; i < creature::kCount; ++i)
            for (int f = 0; f < 4; ++f) gCreature[i][f].pix = bake_creature(creature::kDefs[i], f & 1, f >= 2);
        gCrBaked = true;
    }
    if (gCrUploaded && gCrNight == night()) return;
    for (auto& set : gCreature)
        for (Spr& s : set) {
            if (gCrUploaded) unload(s);
            s.tex = upload(s.pix, true); // 모스링처럼 밤에도 색을 살린다
        }
    gCrUploaded = true;
    gCrNight = night();
}
} // namespace

bool creature_has(int species) {
    return species >= creature::kFirst && species < creature::kFirst + creature::kCount;
}

namespace {
// 전설·히든 고유 동작 — 몸 뒤(before) 또는 앞(after)에 그리는 작은 점들. 마스크에 안 찍는다(클릭 통과)
void legend_extra(int species, int cx, int top, int ground, int tick, bool flip) {
    const int dir = flip ? -1 : 1;
    switch (species) {
    case 30: // 숲의 사슴: 잎이 떨어진다
        for (int k = 0; k < 2; ++k) {
            const int t = (tick + k * 20) % 40;
            DrawPixel(cx - 6 + k * 11 + ((t / 6) % 2), top + t * (ground - top) / 40, pal::moss[0][k]);
        }
        break;
    case 31: // 무지개고래: 가끔 물보라
        if (tick % 48 < 8) {
            const int h = (tick % 48) / 2;
            DrawPixel(cx - 2 * dir, top - 2 - h, pal::waterHi);
            DrawPixel(cx - 4 * dir, top - 1 - h / 2, pal::water);
            DrawPixel(cx, top - 1 - h / 2, pal::water);
        }
        break;
    case 33: // 불씨여우: 꼬리 끝에서 불씨가 피어오른다
        for (int k = 0; k < 2; ++k) {
            const int t = (tick + k * 7) % 14;
            DrawPixel(cx - 8 * dir + (t % 3) - 1, top + 2 - t, t < 7 ? pal::coinHi : pal::cap);
        }
        break;
    case 34: { // 고목 정령: 눈빛이 천천히 밝아졌다 어두워진다
        Color c = pal::lampHi;
        c.a = static_cast<unsigned char>(80 + 60 * ((tick / 4) % 4));
        DrawPixel(cx - 3, top + 7, c);
        DrawPixel(cx + 3, top + 7, c);
        break;
    }
    case 35: // 반딧불: 밤엔 배 주위로 빛
        if (night()) {
            Color g = pal::fly;
            g.a = (tick % 16 < 8) ? 70 : 45;
            for (int dy = -4; dy <= 4; ++dy)
                for (int dx = -5; dx <= 5; ++dx)
                    if (dx * dx + dy * dy <= 20 && dx * dx + dy * dy > 6) DrawPixel(cx + dx, ground - 4 + dy, g);
        }
        break;
    default:
        break;
    }
}
} // namespace

void draw_creature(int species, int mossX, int lift, bool walkFrame, bool eyesClosed, bool flip, int tick) {
    if (!creature_has(species)) return;
    ensure_creatures();
    if (species == 31) lift += 2 + ((tick / 6) % 2);            // 무지개고래: 늘 떠서 둥실
    if (species == 32 && tick % 40 < 6) lift += (tick % 40 < 3) ? tick % 40 * 2 : (6 - tick % 40) * 2; // 달토끼: 가끔 깡충
    const Spr& s = gCreature[species - creature::kFirst][(walkFrame ? 1 : 0) + (eyesClosed ? 2 : 0)];
    const int cx = mossX + 10, sy = surface_y(cx);
    const int top = sy - s.pix.h + 2 - lift;
    const Color sh = night() ? pal::night(pal::mDk) : pal::mDk; // 접지 그림자 (Q5)
    DrawRectangle(cx - 5, sy, 10, 1, sh);
    blit(s, cx - s.pix.w / 2, top, flip);
    legend_extra(species, cx, top, sy, tick, flip);
}

void species_unload() {
    if (!gUploaded) return;
    for (Spr& s : gHead) unload(s);
    for (Spr& s : gMark) unload(s);
    for (Spr& s : gGrow) unload(s);
    if (gCrUploaded)
        for (auto& set : gCreature)
            for (Spr& s : set) unload(s);
    gCrUploaded = false;
    gUploaded = false;
}
} // namespace art
