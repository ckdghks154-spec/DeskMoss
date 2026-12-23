#pragma once
// 문자열 스프라이트 — 한 글자 = 아래 색 표의 키, '.' = 투명. 외곽선은 굽는 단계에서 자동으로 넣는다.
// 원본: docs/art/art-board.html (시안 A)

namespace spr {
inline const char* const DEW[] = {".A..", ".AA.", "AWAA", "AAAa", ".aa."};
inline const char* const DEW_T[] = {".A..", ".AA.", "AAAA", "AAAa", ".aa."}; // 반짝임 꺼진 프레임
inline const char* const FERN[] = {"...h...", "..lhl..", ".l.m.l.", "ll.m.ll", ".l.m.l.",
                                   "ll.m.ll", "...m...", "...m...", "...d..."};
inline const char* const FLOWER[] = {".p.p.", "ppcpp", ".qpq.", "..m..", ".lm..", "..m.."};
inline const char* const DAISY[] = {".w.", "wcw", ".w.", ".m.", "lm."};
inline const char* const MUSH[] = {"..RRR..", ".RSRRR.", "RRRRSRR", "rrrrrrr", "..ttT..", "..ttT..", "..tTT.."};
inline const char* const MUSH2[] = {".RR.", "RSRR", "rrrr", ".tT."};
inline const char* const STONE[] = {"..ss..", ".sssS.", "ssssSS", "SSSSSS"};
inline const char* const HEART[] = {"HW.HH", "HHHHH", ".HHH.", "..H.."};
inline const char* const ZZ[] = {"zzz", "..z", ".z.", "zzz"};
// 바닥 소품 — 높이 3단계를 섞는다 (품질 기준 Q4)
inline const char* const TUFT_A[] = {"h..h", ".lhl", ".ll.", "lmml"};   // 풀포기, 바람 프레임 2개
inline const char* const TUFT_B[] = {".h.h", "hll.", ".ll.", "lmml"};
inline const char* const CLOVER[] = {"c.c.", "ccc.", ".cc.", "..m."};
inline const char* const PEBBLE[] = {".ss.", "ssSS"};
// 정원이 넓어지면 하나씩 섞이는 꽃 (graphics-proposals.md 8번)
inline const char* const BUTTERCUP[] = {"y.y", "yYy", ".y.", ".ml", ".m."};
inline const char* const FORGET[] = {".n....", "ncn.n.", ".nlncn", "..m.n.", "..mm.."}; // 물망초 두 송이
inline const char* const TULIP[] = {".o.o.", ".ooo.", ".oOo.", "..O..", "..m..", "l.m..", ".lm.l", "..ml."};
inline const char* const LAVENDER[] = {"..u..", ".uUu.", "..u..", ".uUu.", "..u..", ".uUu.", "..m..", "l.m.l", ".lml."};
// 나비 — 날갯짓 2프레임 (Q8)
inline const char* const BFLY_A[] = {"yy.yy", "yYbYy", ".y.y."}; // 날개 펼침
inline const char* const BFLY_B[] = {".....", ".YbY.", ".y.y."}; // 날개 접음

// ── 상점 아이콘 (M4) ──
inline const char* const ICON_EXPAND[] = {"....A....", "...AA....", "..AAA....", ".AAAAAAAA", "..AAA....",
                                          "...AA....", "....A....", "..ggggg..", ".gGGGGGg.", "ggggggggg"};
// 상점 버튼: "SHOP" 대문자 글자 아이콘 (3×5 글꼴, S-H-O-P 순서, 15×5)
inline const char* const ICON_SHOP[] = {".XX.X.X.XXX.XXX", "X...X.X.X.X.X.X", ".XX.XXX.X.X.XXX",
                                        "..X.X.X.X.X.X..", "XX..X.X.XXX.X.."};
// 씨앗 주머니: 잎 매듭 + 자루
inline const char* const ICON_SEED[] = {"..bb.bb..", "...bbb...", "..cCCcc..", ".cCCcccc.", ".cCCcccd.",
                                        ".ccccccd.", "..ccccd..", "...cdd..."};
// 상점 탭 4종 (9px 판 안에 들어가게 5px 안팎)
inline const char* const ICON_TAB_GARDEN[] = {"g...g", "gg.gg", ".ggg.", "..g..", "ddddd"};
inline const char* const ICON_TAB_GROW[] = {"..a..", ".aaa.", "aaaaa", "..a..", "..a.."};
inline const char* const ICON_TAB_THEME[] = {"rr.yy", "rr.yy", ".....", "gg.bb", "gg.bb"};
inline const char* const ICON_TAB_ACC[] = {"bb.bb", "bbBbb", "bb.bb"};
inline const char* const ICON_TAB_STAR[] = {"..s..", ".sSs.", "sSSSs", ".sSs.", "..s.."};
// 별가루 품목 5종: 희귀 씨앗(청록 자루) · 전설 씨앗(금 자루) · 별의 축복 · 행운(네잎) · 반짝이는 정원
inline const char* const ICON_DUST[5][7] = {
    {"..b.b..", "...b...", "..rRrr.", ".rRRrrr", ".rRrrrr", "..rrrr.", "...rr.."},
    {"..b.b..", "...b...", "..yYyy.", ".yYYyyy", ".yYyyyy", "..yyyy.", "...yy.."},
    {"...s...", "...s...", ".sSSSs.", "sSSSSSs", ".sSSSs.", "..s.s..", ".s...s."},
    {".gg.gg.", "gGggGgg", "ggg.ggg", "...d...", "ggg.ggg", "gGg.gGg", ".g..gg."},
    {"s.....s", ".......", "...S...", "..SSS..", "...S...", ".......", "s..s..s"},
};
// 성장 업그레이드 5종: 부지런한 손(자판+이슬) · 산들바람 · 깊은 웅덩이 · 큰 이슬 그릇 · 다정한 이웃
inline const char* const ICON_UPG[5][7] = {
    {"...d...", "..ddd..", "...d...", "kkkkkkk", "kKKKKKk", "kKkKkKk", "kkkkkkk"},
    {"wwww...", "....w..", "wwwww.w", "......w", ".wwwww.", "w......", ".www..."},
    {"...p...", "..ppp..", "...p...", ".......", ".wwwww.", "wWwwWww", ".wwwww."},
    {"...d...", "..ddd..", "...d...", ".......", "ccccccc", ".cCCCc.", "..ccc.."},
    {".......", "hh.hh..", "hhhhh..", ".hhhhh.", "..hhhhh", "...hhh.", "....h.."},
};
inline const char* const ICON_CHECK[] = {"....g", "...gg", "g.gg.", "ggg..", ".g..."};
inline const char* const ICON_CLOSE[] = {"XX...XX", "XXX.XXX", ".XXXXX.", "..XXX..", ".XXXXX.", "XXX.XXX", "XX...XX"};

// 풍차 상점 아이콘 (M4) — 움직이는 프레임은 decor_frames.h
inline const char* const DECOR_WINDMILL[] = {"..b...B...b..", "...b..B..b...", "....b.B.b....", "..BBBBHBBBB..",
                                             "....b.B.b....", "...b..B..b...", "..b...B...b..", ".....www.....",
                                             "....wwwww....", "....wWdww....", "....wwwww....", "....wWdww....",
                                             "....wwwww....", "....wWdww....", "...wwwwwww...", "...wWwwdw....",
                                             "..wwwwwwwww..", "..ddddddddd.."};

// 숫자 3×5 (M3 이슬 개수 표시용)
inline const char* const DIGITS[10] = {
    "111101101101111", "010110010010111", "111001111100111", "111001111001111", "101101111001001",
    "111100111001111", "111100111101111", "111001001010010", "111101111101111", "111101111001111",
};
inline const char* const PLUS_ONE[] = {".....X.", ".X..XX.", "XXX..X.", ".X...X.", "....XXX"};
// 'MAX' 3×5 — 상점에서 다 산 품목의 가격 자리 (숫자와 같은 굽기·외곽선)
inline const char* const MAX_GLYPHS[3] = {"101111111101101", "010101111101101", "101101010101101"};
// 'NEW' 3×5 — 뽑기로 새 종류가 왔을 때 머리 위 (art_ui.cpp draw_new)
inline const char* const NEW_GLYPHS[3] = {"110101101101101", "111100111100111", "101101111111101"};
} // namespace spr
