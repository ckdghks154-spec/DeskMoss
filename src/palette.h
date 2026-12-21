#pragma once
// 팔레트 — 시안 A "맑은 아침" (docs/art/art-board.html). 낮 한 벌, 밤은 night() 변환식.
#include "raylib.h"

namespace pal {
constexpr Color rgb(unsigned v, unsigned char a = 255) {
    return Color{static_cast<unsigned char>(v >> 16), static_cast<unsigned char>((v >> 8) & 255),
                 static_cast<unsigned char>(v & 255), a};
}
// 이끼
inline constexpr Color mHi = rgb(0xc6e77c), mLi = rgb(0x8cc85a), mMid = rgb(0x56a04b), mDk = rgb(0x33703f),
                       mDeep = rgb(0x1f4a2f), mOl = rgb(0x14301e), soil = rgb(0x6b4a33);
// 모스링 얼굴·몸
inline constexpr Color bHi = rgb(0xfff8e6), bBase = rgb(0xf4e2bd), bSh = rgb(0xd9be92), bDeep = rgb(0xb39871),
                       bOl = rgb(0x3e2b22);
inline constexpr Color eye = rgb(0x2a2230), eyeHi = rgb(0xffffff), blush = rgb(0xf7998e), mouth = rgb(0x8a4f40);
// 이슬
inline constexpr Color dew = rgb(0x8fdcf7), dewSh = rgb(0x4aa3d6), dewOl = rgb(0x1d3a56);
// 꽃·버섯·돌
inline constexpr Color pet = rgb(0xf590b4), petSh = rgb(0xd0668f), cen = rgb(0xffd25e), wpet = rgb(0xfff6f0),
                       flOl = rgb(0x3d2233);
inline constexpr Color cap = rgb(0xe2583f), capSh = rgb(0xa83b2c), spot = rgb(0xfff1df), stem = rgb(0xefe0c3),
                       stemSh = rgb(0xc9b38c), muOl = rgb(0x3a1e18);
inline constexpr Color stone = rgb(0xa3a395), stoneSh = rgb(0x737367), stOl = rgb(0x2c2c28);
// UI·효과
inline constexpr Color ui = rgb(0xfffdf2), uiOl = rgb(0x1b1d22), heart = rgb(0xff6b86), hOl = rgb(0x5a1f2c),
                       zz = rgb(0xd6e6ff), zOl = rgb(0x2a3550), fly = rgb(0xf4ff9c);
// 장식 8종 재료 (M4): 나무·쇠·등불·물·유리·풍차 날개
inline constexpr Color wood = rgb(0xb0793f), woodHi = rgb(0xd9a45e), woodSh = rgb(0x7a4f2a), woodOl = rgb(0x3a2416);
inline constexpr Color metal = rgb(0x6a7078), metalHi = rgb(0xa8b0b8), lampSh = rgb(0xd9a03a),
                       lamp = rgb(0xffd86b), lampHi = rgb(0xfff3c0), lampOl = rgb(0x2a2430);
inline constexpr Color water = rgb(0x6cc5e8), waterHi = rgb(0xb8ecff), waterOl = rgb(0x1d4a63);
inline constexpr Color glass = rgb(0xa8dcd9), glassHi = rgb(0xe2fbf6), glassSh = rgb(0x6fb1b0),
                       frame = rgb(0xe9e4d0), frameSh = rgb(0xb3aa92), frameOl = rgb(0x3a3a33);
inline constexpr Color blade = rgb(0xf2ead2), bladeSh = rgb(0xc2b18a);
inline constexpr Color coin = rgb(0xf5c542), coinHi = rgb(0xffe89a), coinSh = rgb(0xb8862a), coinOl = rgb(0x4a3212);
// 상점 패널·버튼 (밤 변환 없음 — 화면에 직접 그림)
inline constexpr Color panelBg = rgb(0x1c2a24, 0xf0), panelLine = rgb(0x6f9a78), cellHover = rgb(0x2f4a3a),
                       cellOk = rgb(0x355e3f), cellNo = rgb(0x6a2f35), check = rgb(0x9cf07a);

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
           same(c, cen) || same(c, lamp) || same(c, lampHi) || same(c, waterHi) || same(c, check);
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

inline Color darken(Color c, float k) {
    return Color{static_cast<unsigned char>(c.r * k), static_cast<unsigned char>(c.g * k),
                 static_cast<unsigned char>(c.b * k), 255};
}
} // namespace pal
