#pragma once
// 모스링 12종 생김새 (순서 = 뽑기 일반 1~12번, gacha.cpp 이름표). 격자 한 글자 = 1픽셀, 가운데 열은 9번.
// 격자 0행 = 몸 꼭대기보다 4픽셀 위. 양끝 1픽셀은 외곽선 자리라 비운다 (1~18열만 쓴다).
// 글자: 0~3 = cap(밝음→어둠), a~d = acc, W = 흰색, . = 그대로 둔다
#include "art.h"
#include "palette.h"

namespace art::detail {
constexpr int kTopRows = 10;
struct MossStyle {
    Color cap[4];              // 두건 색
    Color body[4];             // 몸 색 (밝음→어둠)
    Color acc[4];              // 머리 장식 색
    Color bodyOl;              // 몸 외곽선 색
    bool hood;                 // false 면 이끼 두건 없이 몸 위에 바로 모자를 얹는다
    int swayRows;              // 위에서 몇 행까지 흔들리나
    const char* top[kTopRows]; // 첫 칸이 nullptr 면 기본 새싹
};

inline constexpr MossStyle kStyles[kMossStyles] = {
    // 0 새싹
    {{pal::moss[0][0], pal::moss[0][1], pal::moss[0][2], pal::moss[0][3]},
     {pal::bHi, pal::bBase, pal::bSh, pal::bDeep},
     {{}, {}, {}, {}}, pal::bOl, true, 0,
     {nullptr}},
    // 1 단풍잎
    {{pal::moss[1][0], pal::moss[1][1], pal::moss[1][2], pal::moss[1][3]},
     {pal::bHi, pal::bBase, pal::bSh, pal::bDeep},
     {pal::rgb(0xe8573a), pal::rgb(0xa8322c), pal::rgb(0xff8a62), {}}, pal::bOl, true, 5,
     {"...........aa.......", "........ccaaa.......",
      ".......caaaa........", ".......aaaab........",
      "........abb.........", ".........b..........",
      "....................", "....................",
      "....................", "...................."}},
    // 2 서리 고드름
    {{pal::moss[2][0], pal::moss[2][1], pal::moss[2][2], pal::moss[2][3]},
     {pal::bHi, pal::bBase, pal::bSh, pal::bDeep},
     {pal::rgb(0xf0fdff), pal::rgb(0xa9e6f7), pal::rgb(0x5fb4da), {}}, pal::bOl, true, 0,
     {".........a..........", ".........ab.........",
      "......a..ab..a......", "......ab.abc.ab.....",
      "......abbabcbbc.....", "....................",
      "....................", "....................",
      "....................", "...................."}},
    // 3 벚꽃
    {{pal::moss[3][0], pal::moss[3][1], pal::moss[3][2], pal::moss[3][3]},
     {pal::bHi, pal::bBase, pal::bSh, pal::bDeep},
     {pal::wpet, pal::pet, pal::cen, {}}, pal::bOl, true, 5,
     {".......aa.aa........", "......aaabaaa.......",
      ".......abcba........", "......aaabaaa.......",
      ".......aa.aa........", "....................",
      "....................", "....................",
      "....................", "...................."}},
    // 4 버섯
    {{pal::rgb(0xf58a63), pal::cap, pal::capSh, pal::rgb(0x7c2a28)},
     {pal::bHi, pal::bBase, pal::bSh, pal::bDeep},
     {pal::cap, pal::capSh, pal::rgb(0xf58a63), pal::spot}, pal::bOl, false, 0,
     {"....................", "......ccccccc.......",
      "....ccddaaaaaaa.....", "...caaddaaaddaaa....",
      "..caaaaaaaaddaadb...", "..aaddaaaaaaaaadb...",
      "..aaddaaaddaaaabb...", "..bbaaaaaddaaabbb...",
      "...bbbbbbbbbbbbb....", "...................."}},
    // 5 도토리
    {{pal::rgb(0xb98350), pal::rgb(0x8f5d36), pal::rgb(0x6b4228), pal::rgb(0x4e3020)},
     {pal::rgb(0xf9dfa8), pal::rgb(0xe8be7e), pal::rgb(0xc48f55), pal::rgb(0x93663c)},
     {pal::rgb(0x8f5d36), pal::rgb(0x6b4228), pal::rgb(0xb98350), {}}, pal::bOl, false, 0,
     {".........b..........", ".........bb.........",
      "......ccccaaa.......", "....ccccaaaaaab.....",
      "...cbbaabbaabbb.....", "...ccaaaaaaaabb.....",
      "..cabbaabbaabbbbb...", "..bbbbbbbbbbbbbbb...",
      "....................", "...................."}},
    // 6 고양이버들
    {{pal::rgb(0xf3eeff), pal::rgb(0xcdc3ea), pal::rgb(0x9d8fc8), pal::rgb(0x685c96)},
     {pal::bHi, pal::bBase, pal::bSh, pal::bDeep},
     {pal::rgb(0xf8a398), {}, {}, {}}, pal::bOl, true, 0,
     {"....................", "....0.........1.....",
      "....00.......12.....", "....0a1.....1a2.....",
      "....0aa1.3.1aa2.....", "....0aa3.3.3aa2.....",
      "....01.......12.....", "....................",
      "....................", "...................."}},
    // 7 토끼풀
    {{pal::rgb(0xfbfff0), pal::rgb(0xdaecca), pal::rgb(0xaacf9f), pal::rgb(0x5f9168)},
     {pal::bHi, pal::bBase, pal::bSh, pal::bDeep},
     {pal::rgb(0xf8a398), {}, {}, {}}, pal::bOl, true, 1,
     {".....0.......1......", "....0a1.....1a2.....",
      "....0a1.....1a2.....", "....0a1.....1a2.....",
      "....0a1.....1a2.....", ".....01.....12......",
      "....................", "....................",
      "....................", "...................."}},
    // 8 꿀벌
    {{pal::rgb(0xfff0a0), pal::rgb(0xffd15c), pal::rgb(0xeda62f), pal::rgb(0x96521f)},
     {pal::bHi, pal::bBase, pal::bSh, pal::bDeep},
     {pal::glass, pal::glassSh, {}, pal::rgb(0x5e3d2a)}, pal::bOl, true, 4,
     {"....................", ".....1.......1......",
      "......d.....d.......", ".......d...d........",
      "....................", "......ddddddd.......",
      ".aa..d.......d..aa..", ".aaa..ddddddd..aaa..",
      "..abdd.......ddba...", "...................."}},
    // 9 물방울
    {{pal::rgb(0xe2fbff), pal::rgb(0x8fdaf5), pal::rgb(0x4aa1d4), pal::rgb(0x2b6fa3)},
     {pal::rgb(0xf4fdff), pal::rgb(0xd3f0fb), pal::rgb(0xa3d2ea), pal::rgb(0x6c9dc0)},
     {{}, {}, {}, {}}, pal::rgb(0x24425c), true, 2,
     {".........1..........", ".........11.........",
      "........011.........", "........0112........",
      ".......001122.......", "......0011122.......",
      "......W0............", ".....WW.............",
      "....................", "...................."}},
    // 10 별밤
    {{pal::rgb(0x9aa8f2), pal::rgb(0x6a78d0), pal::rgb(0x4858ac), pal::rgb(0x35407f)},
     {pal::rgb(0xf2eeff), pal::rgb(0xd9d2f2), pal::rgb(0xaea5d5), pal::rgb(0x8078ab)},
     {pal::lamp, pal::lampHi, {}, {}}, pal::rgb(0x2a2748), true, 4,
     {".........b..........", ".......bbbaa........",
      "........aaa.........", ".......a...a........",
      "....................", "....................",
      "....................", "....................",
      "....................", "...................."}},
    // 11 왕관
    {{pal::rgb(0xff9a8c), pal::rgb(0xd63f4c), pal::rgb(0x9c2642), pal::rgb(0x621a36)},
     {pal::bHi, pal::bBase, pal::bSh, pal::bDeep},
     {pal::cen, pal::lampHi, pal::rgb(0x8fdaf5), pal::lampSh}, pal::bOl, true, 0,
     {"......b..b..a.......", "......ba.b.aa.......",
      "......bababaa.......", "......bbacaad.......",
      "......ddddddd.......", "....................",
      "....................", "....................",
      "....................", "...................."}},
};
} // namespace art::detail
