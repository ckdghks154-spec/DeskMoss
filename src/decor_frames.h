#pragma once
// 장식 8종 움직임 프레임과 곁들임 그림 (docs/art/graphics-proposals.md 4번). 글자 = art_decor.cpp 의 색 표, '.' = 투명.
// 0번 프레임 = 가만히 있는 모습. 프레임마다 줄 수가 달라도 바닥 줄에 맞춰 그린다.

namespace spr {
struct Grid {
    const char* const* rows;
    int n;
};
template <int N> constexpr Grid grid(const char* const (&rows)[N]) { return {rows, N}; }

inline const char* const MUSH_F0[] = {"...RRR...", "..RSRRR..", ".RRRRSRR.", "RRRRSRRRR", "rrrrrrrrr",
    "...ttt...", "...tTt...", "..ttTtt.."};
inline const char* const MUSH_F1[] = {"...RRR...", "..RSRRR..", ".RRRRSRR.", "RRRRSRRRR", "rrrrrrrrr",
    "...tTt...", "..ttTtt.."};
inline const char* const PEBBLE_F0[] = {"...sss..", "..sSSss.", ".sssSSss", "ssSSssss", "sSSsssss"};
inline const char* const LANTERN_F0[] = {"...mmm...", "..mLLLm..", "..mLWLm..", "..mLLLm..", "..mlllm..",
    "...mmm...", "...mmm...", "...mmm...", "...mmm...", "..mmmmm..", ".mmmmmmm."};
inline const char* const LANTERN_F1[] = {"...mmm...", "..mLWLm..", "..mLWLm..", "..mLLLm..", "..mlLlm..",
    "...mmm...", "...mmm...", "...mmm...", "...mmm...", "..mmmmm..", ".mmmmmmm."};
inline const char* const LANTERN_F2[] = {"...mmm...", "..mLLLm..", "..mLLLm..", "..mLLLm..", "..mlllm..",
    "...mmm...", "...mmm...", "...mmm...", "...mmm...", "..mmmmm..", ".mmmmmmm."};
inline const char* const PUDDLE_F0[] = {"...gggggg...", ".ggwWWwwwgg.", "gwwWWwwwwwwg", ".gwwwwwwwg.."};
inline const char* const PUDDLE_F1[] = {"...gggggg...", ".ggwwwWWwgg.", "gwwwwWWwwwwg", ".gwwwwwwwg.."};
inline const char* const PUDDLE_F2[] = {"...gggggg...", ".ggwwwwWWgg.", "gwwwwwwWWwwg", ".gwwwwwwwg.."};
inline const char* const PUDDLE_F3[] = {"...gggggg...", ".ggwwWwwwgg.", "gwwwWwWwwwwg", ".gwwwWwwwg.."};
inline const char* const PUDDLE_F4[] = {"...gggggg...", ".ggWWWWWWgg.", "gwWwwwwwwWwg", ".gwWWWWWWg.."};
inline const char* const FERN_F0[] = {".....h.....", "....hlh....", "...h.l.h...", "..hl.m.lh..", "...l.m.l...",
    "..ll.m.ll..", "...l.m.l...", "....lml....", ".....m.....", ".....m.....", "....dmd...."};
inline const char* const FERN_F1[] = {"......h....", ".....hlh...", "....h.l.h..", "...hl.m.lh.", "....l.m.l..",
    "...ll.m.ll.", "...l.m.l...", "....lml....", ".....m.....", ".....m.....", "....dmd...."};
inline const char* const FERN_F2[] = {"....h......", "...hlh.....", "..h.l.h....", ".hl.m.lh...", "..l.m.l....",
    ".ll.m.ll...", "...l.m.l...", "....lml....", ".....m.....", ".....m.....", "....dmd...."};
inline const char* const BENCH_F0[] = {".WWWWWWWWWW.", "WwwwwwwwwwwW", "WwwwwwwwwwwW", ".WWWWWWWWWW.",
    ".WddddddddW.", ".W.W....W.W.", ".W.W....W.W.", ".W.W....W.W.", ".W.W....W.W."};
inline const char* const WINDMILL_F0[] = {"......bB.....", "......bB.....", "......bB.....", "......bB.....",
    "......b......", "BBBB..b......", "bbbbbbHbbbbbb", "....wwbwwBBBB", "....wwbww....", "....wBbww....",
    "....wBbww....", "....wBbww....", "....wBbww....", "....wWdww....", "....wwwww....", "...wwwwwww...",
    "...wWwwwdw...", "..wwwwwwwww..", "..wwwwwwwww..", "..ddddddddd.."};
inline const char* const WINDMILL_F1[] = {".............", "........bB...", "........bB...", ".BBB...bBB...",
    ".bbBB..bB....", "...bb.b......", ".....bHb.....", "....wwbwbb...", "....BbwwBBbb.", "...BBbdwwBBB.",
    "...Bbwwww....", "...BbWdww....", "....wwwww....", "....wWdww....", "....wwwww....", "...wwwwwww...",
    "...wWwwwdw...", "..wwwwwwwww..", "..wwwwwwwww..", "..ddddddddd.."};
inline const char* const WINDMILL_F2[] = {".............", "..BB.........", "..bBB.....bB.", "...bBB...bBB.",
    "....b...bBB..", ".....b.b.B...", ".....wHw.....", "...Bwbwbw....", "..BBbwwwb....", ".BBbwWdBBb...",
    ".Bb.wwwwBBb..", "....wWdwwBB..", "....wwwww....", "....wWdww....", "....wwwww....", "...wwwwwww...",
    "...wWwwwdw...", "..wwwwwwwww..", "..wwwwwwwww..", "..ddddddddd.."};
inline const char* const WINDMILL_F3[] = {"....bB.......", "....bB.......", "....bBB......", ".....bB......",
    ".....b....bbb", "......b.bbBBB", "..BB.bHb.BB..", "BBBbbwbww....", "bbb.wwwbw....", "....wWBbw....",
    "....wwBBb....", "....wWdBb....", "....wwwBb....", "....wWdww....", "....wwwww....", "...wwwwwww...",
    "...wWwwwdw...", "..wwwwwwwww..", "..wwwwwwwww..", "..ddddddddd.."};
inline const char* const GREENHOUSE_F0[] = {"....GGGG....", "...GggggG...", "..GgGggGgG..", ".GggGggGggG.",
    "GGGGGGGGGGGG", "FggggggggggF", "FgGggGGggGgF", "FgggGggGgggF", "FgGggGGggGgF", "FggggggggggF",
    "ffffffffffff"};

// 곁들임: 조약돌의 무당벌레, 벤치에 놀러 오는 새, 온실 김
inline const char* const FX_BUG[] = {"RR.", "RRk"};
inline const char* const FX_BIRD[] = {"..bb.", "..bky", "bbbo.", ".bbo."};
inline const char* const FX_BIRD_FLY_A[] = {"b.b...", ".bbbky", "..bbo."};
inline const char* const FX_BIRD_FLY_B[] = {"......", "bbbbky", ".bboo."};
inline const char* const FX_BIRD_SLEEP_A[] = {"..bbb.", ".bbkky", "bbbbo.", "..boo."};
inline const char* const FX_BIRD_SLEEP_B[] = {"......", "..bbb.", ".bbkky", "bbbboo"};
inline const char* const FX_SPORE[] = {"s"};
inline const char* const FX_PUFF_S[] = {"vv", "vv"};
inline const char* const FX_PUFF_L[] = {"vv", "vv"};

// 장식 종류 순서 = 상점 순서 (0 버섯 … 7 온실)
inline constexpr int kDecorFrames[8] = {2, 1, 3, 5, 3, 1, 4, 1};
inline constexpr Grid DECOR_FRAMES[8][5] = {
    {grid(MUSH_F0), grid(MUSH_F1)},
    {grid(PEBBLE_F0)},
    {grid(LANTERN_F0), grid(LANTERN_F1), grid(LANTERN_F2)},
    {grid(PUDDLE_F0), grid(PUDDLE_F1), grid(PUDDLE_F2), grid(PUDDLE_F3), grid(PUDDLE_F4)},
    {grid(FERN_F0), grid(FERN_F1), grid(FERN_F2)},
    {grid(BENCH_F0)},
    {grid(WINDMILL_F0), grid(WINDMILL_F1), grid(WINDMILL_F2), grid(WINDMILL_F3)},
    {grid(GREENHOUSE_F0)},
};
} // namespace spr
