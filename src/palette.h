#pragma once
// 팔레트 — 시안 A "맑은 아침" (docs/art/art-board.html). 낮 한 벌, 밤은 night() 변환식.
#include "raylib.h"

namespace pal {
constexpr Color rgb(unsigned v, unsigned char a = 255) {
    return Color{static_cast<unsigned char>(v >> 16), static_cast<unsigned char>((v >> 8) & 255),
                 static_cast<unsigned char>(v & 255), a};
}
// 이끼 — 밝은 쪽은 노랑으로, 어두운 쪽은 청록으로 색조 이동 (품질 기준 Q6)
inline constexpr Color mHi = rgb(0xd8ee86), mLi = rgb(0x93cb5c), mMid = rgb(0x52a052), mDk = rgb(0x2e6c4e),
                       mDeep = rgb(0x1b4339), mOl = rgb(0x0f2a25), soil = rgb(0x5b4038), soilHi = rgb(0x7a5a4a);
// 뒤쪽 풀 실루엣 (앞 이끼보다 어둡고 차갑게 — Q1)
inline constexpr Color bk = rgb(0x2f6a57), bkTip = rgb(0x4f8c66);
inline constexpr Color clover = rgb(0x6fbf6a);
// 모스링 얼굴·몸
inline constexpr Color bHi = rgb(0xfff8e6), bBase = rgb(0xf4e2bd), bSh = rgb(0xd9b994), bDeep = rgb(0xab8c7c),
                       bOl = rgb(0x3e2b22);
inline constexpr Color eye = rgb(0x2a2230), eyeHi = rgb(0xffffff), blush = rgb(0xf7998e), mouth = rgb(0x8a4f40);
// 이슬
inline constexpr Color dew = rgb(0x8fdcf7), dewSh = rgb(0x4aa3d6), dewOl = rgb(0x1d3a56);
// 꽃·버섯·돌
inline constexpr Color pet = rgb(0xf590b4), petSh = rgb(0xd0668f), cen = rgb(0xffd25e), wpet = rgb(0xfff6f0),
                       flOl = rgb(0x3d2233);
// 넓힐수록 늘어나는 꽃 색: 노랑·파랑·주황·보라
inline constexpr Color butter = rgb(0xffe566), butterSh = rgb(0xe3a832), butterOl = rgb(0x4a3a14);
inline constexpr Color forget = rgb(0x86b8ff), forgetOl = rgb(0x1f2f5c);
inline constexpr Color tulip = rgb(0xff9b57), tulipSh = rgb(0xd8622f), tulipOl = rgb(0x4a2214);
inline constexpr Color lav = rgb(0xc3a6ff), lavSh = rgb(0x8c6bd6), lavOl = rgb(0x2e2150);
inline constexpr Color cap = rgb(0xe2583f), capSh = rgb(0xa83b2c), spot = rgb(0xfff1df), stem = rgb(0xefe0c3),
                       stemSh = rgb(0xc9b38c), muOl = rgb(0x3a1e18);
inline constexpr Color stone = rgb(0xa3a395), stoneSh = rgb(0x737367), stOl = rgb(0x2c2c28);
// UI·효과
inline constexpr Color ui = rgb(0xfffdf2), uiOl = rgb(0x1b1d22), heart = rgb(0xff6b86), hOl = rgb(0x5a1f2c),
                       zz = rgb(0xd6e6ff), zOl = rgb(0x2a3550), fly = rgb(0xf4ff9c);
// 이슬 개수 받침 판 (Q7)
inline constexpr Color panel = rgb(0x1f242b), panelEdge = rgb(0x48525f);
// 나비 (낮 생동감 — Q8)
inline constexpr Color bfly = rgb(0xffd3e6), bflyB = rgb(0xfffaf4), bflyOl = rgb(0x6a3a52); // 연분홍 나비
// 장식 8종 재료 (M4): 나무·쇠·등불·물·유리·풍차 날개
inline constexpr Color wood = rgb(0xb0793f), woodHi = rgb(0xd9a45e), woodSh = rgb(0x7a4f2a), woodOl = rgb(0x3a2416);
inline constexpr Color metal = rgb(0x6a7078), metalHi = rgb(0xa8b0b8), lampSh = rgb(0xd9a03a),
                       lamp = rgb(0xffd86b), lampHi = rgb(0xfff3c0), lampOl = rgb(0x2a2430);
inline constexpr Color water = rgb(0x6cc5e8), waterHi = rgb(0xb8ecff), waterOl = rgb(0x1d4a63);
inline constexpr Color glass = rgb(0xa8dcd9), glassHi = rgb(0xe2fbf6), glassSh = rgb(0x6fb1b0), glassDim = rgb(0x587465),
                       frame = rgb(0xe9e4d0), frameSh = rgb(0xb3aa92), frameOl = rgb(0x3a3a33);
inline constexpr Color blade = rgb(0xf2ead2), bladeSh = rgb(0xc2b18a);
inline constexpr Color coin = rgb(0xf5c542), coinHi = rgb(0xffe89a), coinSh = rgb(0xb8862a), coinOl = rgb(0x4a3212);
// 상점 패널·버튼 (밤 변환 없음 — 화면에 직접 그림)
inline constexpr Color panelBg = rgb(0x18231f), panelLine = rgb(0x6f9a78), panelBar = rgb(0x0f1815),
                       cell = rgb(0x263a30), cellSh = rgb(0x1e2e27), cellEdge = rgb(0x3b5747),
                       cellOk = rgb(0x3a6a48), cellOkSh = rgb(0x2d5439), check = rgb(0x9cf07a),
                       cellNo = rgb(0x4a2d33), cellNoSh = rgb(0x3b2329), cellNoEdge = rgb(0xc9656d), priceNo = rgb(0xf08a86);

// 모스링 이끼 색 4종: [밝음, 중간밝음, 중간, 어둠]  초록 · 가을 · 서리 · 벚꽃
inline constexpr Color moss[4][4] = {
    {rgb(0xc6e77c), rgb(0x8cc85a), rgb(0x56a04b), rgb(0x33703f)},
    {rgb(0xffd88a), rgb(0xf2a44c), rgb(0xd2723a), rgb(0x9c4c2c)},
    {rgb(0xc2f2e6), rgb(0x76d3c4), rgb(0x3f9e9a), rgb(0x2a6b72)},
    {rgb(0xffd9e7), rgb(0xf6a3c3), rgb(0xd77496), rgb(0xa24c6c)},
};

inline bool same(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; }

// 밤에도 그대로 빛나는 색
inline bool glows(Color c) {
    return same(c, dew) || same(c, eyeHi) || same(c, fly) || same(c, zz) || same(c, ui) || same(c, heart) ||
           same(c, cen) || same(c, panel) || same(c, panelEdge) || same(c, lamp) || same(c, lampHi) ||
           same(c, waterHi) || same(c, check);
}

// 밤 변환: 어둡게·푸르게 (19시~6시)
inline Color night(Color c) {
    if (c.a == 0 || glows(c)) return c;
    auto f = [](float v, float k, float add) {
        float r = v * k + add;
        return static_cast<unsigned char>(r > 255 ? 255 : r);
    };
    return Color{f(c.r, 0.42f, 10), f(c.g, 0.5f, 16), f(c.b, 0.62f, 44), 255};
}

// 밤 변환 (약하게): 모스링은 밤에도 12종이 구분돼야 한다 (Q9)
inline Color nightSoft(Color c) {
    if (c.a == 0 || glows(c)) return c;
    auto f = [](float v, float k, float add) {
        float r = v * k + add;
        return static_cast<unsigned char>(r > 255 ? 255 : r);
    };
    return Color{f(c.r, 0.68f, 6), f(c.g, 0.7f, 12), f(c.b, 0.78f, 34), 255};
}

// 꾸미기 키트 색 테마 (kit.h): 바닥 이끼·뒤 풀·클로버 9색만 바꾼다. 모스링 몸 색은 그대로.
// 순서: mHi mLi mMid mDk mDeep mOl bk bkTip clover. 흰색은 eyeHi(ffffff)와 겹치면 밤에 안 어두워져 fdfdfd
inline constexpr Color themeBase[9] = {mHi, mLi, mMid, mDk, mDeep, mOl, bk, bkTip, clover};
inline constexpr Color themes[7][9] = {
    {rgb(0xffd27a), rgb(0xf2a14b), rgb(0xd2703a), rgb(0x9c4a2c), rgb(0x6a3324), rgb(0x3a1c14), rgb(0x8a4a2c), rgb(0xb8733c), rgb(0xe8913f)}, // 가을 단풍
    {rgb(0xffe0ec), rgb(0xf8b4cd), rgb(0xe283a6), rgb(0xb45a7c), rgb(0x7d3c5a), rgb(0x40202f), rgb(0x9a5c78), rgb(0xc987a4), rgb(0xf0a0c0)}, // 벚꽃
    {rgb(0xfdfdfd), rgb(0xe6f0f7), rgb(0xc2d6e4), rgb(0x8fa9bf), rgb(0x5d7890), rgb(0x2a3a4a), rgb(0x6f8aa0), rgb(0xa6bfd2), rgb(0xd0e2ee)}, // 겨울 눈
    {rgb(0x9ff5e8), rgb(0x5fdcc8), rgb(0x2fb3a6), rgb(0x1f7f80), rgb(0x175a63), rgb(0x0b2b33), rgb(0x2a8a8c), rgb(0x5cc4bd), rgb(0x7fe3d0)}, // 여름 바다
    {rgb(0xffd1a6), rgb(0xff9f7a), rgb(0xe86f6a), rgb(0xb14a62), rgb(0x7a3157), rgb(0x3a1630), rgb(0xa0496a), rgb(0xe07b72), rgb(0xffb38a)}, // 노을
    {rgb(0xeee0ff), rgb(0xcdb4f5), rgb(0xa98ade), rgb(0x7d63b5), rgb(0x574587), rgb(0x2a1f45), rgb(0x7a62a8), rgb(0xb39be0), rgb(0xd8c4ff)}, // 라벤더
    {rgb(0xfff3a8), rgb(0xf3d35a), rgb(0xd4ab2e), rgb(0xa07c22), rgb(0x6f561a), rgb(0x33270a), rgb(0x9a7a22), rgb(0xd9b648), rgb(0xffe27a)}, // 황금 이끼
};
inline Color themed(Color c, int theme) {
    if (theme <= 0 || theme > 7) return c;
    for (int i = 0; i < 9; ++i)
        if (same(c, themeBase[i])) return themes[theme - 1][i];
    return c;
}

inline Color darken(Color c, float k) {
    return Color{static_cast<unsigned char>(c.r * k), static_cast<unsigned char>(c.g * k),
                 static_cast<unsigned char>(c.b * k), 255};
}
} // namespace pal
