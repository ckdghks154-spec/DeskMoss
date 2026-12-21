#pragma once

namespace DeskMoss {

// Sprite definitions (1 char = 0-9, a-f palette index, '.' = transparent)

// Mossling Walk Frame 0 (8x8)
static const char* MOSSLING_WALK_0[] = {
    "..3333..",
    ".344443.",
    "34544543",
    "34444443",
    "34444443",
    ".344443.",
    "..3..3..",
    "..3..3..",
};

// Mossling Walk Frame 1 (8x8)
static const char* MOSSLING_WALK_1[] = {
    "..3333..",
    ".344443.",
    "34544543",
    "34444443",
    "34444443",
    ".344443.",
    "..3.3...",
    "...3.3..",
};

// Mossling Rest / Idle (8x8)
static const char* MOSSLING_REST[] = {
    "...333..",
    "..34443.",
    ".3454433",
    ".3444443",
    "..34443.",
    "...333..",
    "........",
    "........",
};

// Mossling Sleep (8x8 with Zz indicator or expression)
static const char* MOSSLING_SLEEP[] = {
    "........",
    "...333..",
    "..32223.",
    ".3222223",
    ".3222223",
    "..33333.",
    "........",
    "........",
};

// Dew drop (4x4)
static const char* DEW_DROP[] = {
    ".bb.",
    "bbbb",
    "bbbc",
    ".bbc",
};

// Moss tile edge (16x16)
static const char* TILE_EDGE[] = {
    "1111111111111111",
    "1223333333333321",
    "1345433333454331",
    "1354333333354331",
    "1333333333333331",
    "1111111111111111",
    "........",
    "........",
};

// Decorations (various sizes, e.g. 8x8 or 16x16)
// 1. Mushroom
static const char* DECOR_MUSHROOM[] = {
    "..eee...",
    ".eeffde.",
    "eeeeeeee",
    "...77...",
    "...77...",
    "...77...",
    "........",
    "........",
};

// 2. Pebble
static const char* DECOR_PEBBLE[] = {
    "........",
    "...9a...",
    "..9aa9..",
    ".9aaaa9.",
    "........",
    "........",
    "........",
    "........",
};

// 3. Lantern
static const char* DECOR_LANTERN[] = {
    "...77...",
    "..7dd7..",
    "..7dd7..",
    "...77...",
    "...77...",
    "..7777..",
    ".777777.",
    "........",
};

// 4. Puddle
static const char* DECOR_PUDDLE[] = {
    "........",
    "...bb...",
    "..bbbb..",
    ".bbbbbb.",
    "..bbbb..",
    "...bb...",
    "........",
    "........",
};

// 5. Fern
static const char* DECOR_FERN[] = {
    "...4....",
    "..343...",
    ".34343..",
    "..343...",
    "...2....",
    "...2....",
    "..777...",
    "........",
};

// 6. Wooden Chair
static const char* DECOR_CHAIR[] = {
    "...77...",
    "...77...",
    ".77777..",
    "...7.7..",
    "...7.7..",
    "........",
    "........",
    "........",
};

// 7. Windmill
static const char* DECOR_WINDMILL[] = {
    "...8....",
    "..888...",
    ".88d88..",
    "..888...",
    "...8....",
    "..888...",
    ".87788..",
    "........",
};

// 8. Greenhouse
static const char* DECOR_GREENHOUSE[] = {
    "..aaaa..",
    ".abbbba.",
    ".abbbba.",
    ".abbbba.",
    ".a6666a.",
    "........",
    "........",
    "........",
};

// Heart (8x8)
static const char* EFFECT_HEART[] = {
    ".e.e....",
    "eeee....",
    "eeee....",
    ".eee....",
    "..e.....",
    "........",
    "........",
    "........",
};

} // namespace DeskMoss
