#pragma once
// 희귀·전설·히든 모스링 20종 외형 — tools/creatures/creatures.py 가 만든다. 손으로 고치지 말 것.
// 한 종류 = 서기·걷기 두 프레임. 'e' 는 눈(잘 때 감은 눈), 나머지 글자는 그 종류의 색표.
#include <cstdint>

namespace creature {
struct Key { char ch; uint32_t rgb; };
struct Def { const char* const* a; const char* const* b; int rows; const Key* keys; int nkeys; };

// 20 이끼거북
inline const char* const A20[] = {"...yyyyy......", "..yggGggy.....", ".ygGgggGgy.ss.", ".ggggGggggsehs", "ygGgggggGgssss", "gggGgggGgggSS.", "GGGGGGGGGGGG..", ".SS...SS......", ".SS...SS......"};
inline const char* const B20[] = {"...yyyyy......", "..yggGggy.....", ".ygGgggGgy.ss.", ".ggggGggggsehs", "ygGgggggGgssss", "gggGgggGgggSS.", "GGGGGGGGGGGG..", "..SS...SS.....", "..SS...SS....."};
inline const Key K20[] = {{'y', 0xc6e77c}, {'g', 0x6fbf6a}, {'G', 0x3f8a4a}, {'s', 0xe8d29a}, {'S', 0xb39a5a}, {'h', 0xffffff}};
// 21 구름양
inline const char* const A21[] = {"..wWw.wWw.....", ".wwwwwwwwww...", "wwWwwwwwWwwff.", "wwwwwwWwwwfeff", "wWwwwwwwwwffFf", ".wwwWwwwwww...", "..wwwwwwww....", "..f..f.f..f...", "..f..f.f..f..."};
inline const char* const B21[] = {"..wWw.wWw.....", ".wwwwwwwwww...", "wwWwwwwwWwwff.", "wwwwwwWwwwfeff", "wWwwwwwwwwffFf", ".wwwWwwwwww...", "..wwwwwwww....", "...f..f..f.f..", "...f..f..f.f.."};
inline const Key K21[] = {{'w', 0xfdfdf6}, {'W', 0xdfe6ef}, {'f', 0x4a3f48}, {'F', 0x6b5d66}};
// 22 이슬여우
inline const char* const A22[] = {"........b...b.", ".......bBb.bBb", "BB.....bbbbbbb", "bBb....bebbebn", "bbBb..bbwwwwb.", ".bbbbbbbbwwb..", "..bBbbbbbbbb..", "...bbbbbbbb...", "...b.b..b.b...", "...B.B..B.B..."};
inline const char* const B22[] = {"........b...b.", ".......bBb.bBb", "BB.....bbbbbbb", "bBb....bebbebn", "bbBb..bbwwwwb.", ".bbbbbbbbwwb..", "..bBbbbbbbbb..", "...bbbbbbbb...", "....b.b..b.b..", "....B.B..B.B.."};
inline const Key K22[] = {{'b', 0x8fdcf7}, {'B', 0x4aa3d6}, {'w', 0xe2fbf6}, {'n', 0x1d3a56}};
// 23 두더지
inline const char* const A23[] = {"...mmmmmm....", "..mmmmmmmm...", ".mmmMmmmmmm..", ".mmmmmmmemmp.", "mmMmmmmmmmmpp", "mmmmmmmmmmmm.", ".mmmmMmmmmm..", ".cc.....cc...", "............."};
inline const char* const B23[] = {"...mmmmmm....", "..mmmmmmmm...", ".mmmMmmmmmm..", ".mmmmmmmemmp.", "mmMmmmmmmmmpp", "mmmmmmmmmmmm.", ".mmmmMmmmmm..", "..cc...cc....", "............."};
inline const Key K23[] = {{'m', 0x8a6a5c}, {'M', 0x6b4f45}, {'p', 0xf7998e}, {'c', 0xe8d29a}};
// 24 버들부엉이
inline const char* const A24[] = {"g..........g..", "gg.ooooooo.gg.", ".gooooooooog..", ".owwwwowwwwo..", ".owyewowyewo..", ".owwwwowwwwo..", ".ooooyyyoooo..", ".oOwwwwwwwOo..", "..oOwwwwwOo...", "...ooooooo....", "....y...y.....", ".............."};
inline const char* const B24[] = {"g..........g..", "gg.ooooooo.gg.", ".gooooooooog..", ".owwwwowwwwo..", ".owyewowyewo..", ".owwwwowwwwo..", ".ooooyyyoooo..", ".oOwwwwwwwOo..", "..oOwwwwwOo...", "...ooooooo....", "....y...y.....", ".............."};
inline const Key K24[] = {{'o', 0xb08a5c}, {'O', 0x7a5a3a}, {'w', 0xf4e8cf}, {'y', 0xffd25e}, {'g', 0x93cb5c}};
// 25 연잎개구리
inline const char* const A25[] = {"..LllllllL....", ".LlllpllllL...", "..ffw...wff...", ".ffwew.wewff..", ".fffffffffff..", "fFffffffffFff.", "fffpppppppfff.", ".fffffffffff..", "ff.f.....f.ff.", ".............."};
inline const char* const B25[] = {"..LllllllL....", ".LlllpllllL...", "..ffw...wff...", ".ffwew.wewff..", ".fffffffffff..", "fFffffffffFff.", "fffpppppppfff.", ".fffffffffff..", ".ff.f...f.ff..", ".............."};
inline const Key K25[] = {{'l', 0x52a052}, {'L', 0x2e6c4e}, {'f', 0x93cb5c}, {'F', 0x6fbf6a}, {'w', 0xffffff}, {'p', 0xf590b4}};
// 26 솜털햄스터
inline const char* const A26[] = {"..oo....oo....", ".opoooooopo...", ".oooooooooo...", "ooweoooowewo..", "oowwwwwwwwwo..", "oowwppwwwwoo..", ".oowwwwwwoo...", "..oooooooo....", "..ww....ww....", ".............."};
inline const char* const B26[] = {"..oo....oo....", ".opoooooopo...", ".oooooooooo...", "ooweoooowewo..", "oowwwwwwwwwo..", "oowwppwwwwoo..", ".oowwwwwwoo...", "..oooooooo....", "...ww..ww.....", ".............."};
inline const Key K26[] = {{'o', 0xf2a44c}, {'O', 0xd2723a}, {'w', 0xfff6f0}, {'p', 0xf590b4}};
// 27 잎새
inline const char* const A27[] = {".....yy.......", "....yggg......", "...ygggGgg....", "..ygGgggGggg..", ".ygwegggwegg..", ".ggGggggGgggg.", "..gggGgggGgg..", "...ggggGggg...", ".....GGG......", "....G...G.....", "....G...G....."};
inline const char* const B27[] = {".....yy.......", "....yggg......", "...ygggGgg....", "..ygGgggGggg..", ".ygwegggwegg..", ".ggGggggGgggg.", "..gggGgggGgg..", "...ggggGggg...", ".....GGG......", ".....G.G......", ".....G.G......"};
inline const Key K27[] = {{'g', 0x6fbf6a}, {'G', 0x3f8a4a}, {'y', 0xc6e77c}, {'w', 0xfff6f0}};
// 28 호박벌
inline const char* const A28[] = {"..n.......n...", "...n.ww.wn....", "...wwWwwWww...", "..yyyyyyyyyy..", ".yyeyyyyyeyyn.", ".nnnnnnnnnnnn.", ".yyyYyyyyYyyy.", ".nnnnnnnnnnnn.", "..yyyyyyyyyy..", "...n..n..n....", ".............."};
inline const char* const B28[] = {"..n.......n...", "...n.ww.wn....", "...wwWwwWww...", "..yyyyyyyyyy..", ".yyeyyyyyeyyn.", ".nnnnnnnnnnnn.", ".yyyYyyyyYyyy.", ".nnnnnnnnnnnn.", "..yyyyyyyyyy..", "....n..n..n...", ".............."};
inline const Key K28[] = {{'y', 0xf5c542}, {'Y', 0xffe89a}, {'n', 0x3a2e28}, {'w', 0xe8f6ff}, {'W', 0xb8d8ec}};
// 29 수정달팽이
inline const char* const A29[] = {"...cCc........", "..cCcuCc......", ".cCuccCuc.....", ".CcCuuCcC..s.s", ".cuCccCuc..s.s", "..cCuCcC..sss.", "...cCcc..sesss", "ssssssssssssss", ".SSSSSSSSSSSS.", ".............."};
inline const char* const B29[] = {"...cCc........", "..cCcuCc......", ".cCuccCuc.....", ".CcCuuCcC..s.s", ".cuCccCuc..s.s", "..cCuCcC..sss.", "...cCcc..sesss", "ssssssssssssss", "SSSSSSSSSSSS..", ".............."};
inline const Key K29[] = {{'c', 0xc2f2e6}, {'C', 0x76d3c4}, {'u', 0x3f9e9a}, {'s', 0xf4e2bd}, {'S', 0xd9b994}};
// 30 숲의 사슴
inline const char* const A30[] = {"g.a.a...a.a.g...", ".aa.a...a.aa....", "..aaa...aaa.....", "....adddda......", "....ddeddedd....", ".....ddwwdd.....", "......dddd......", "..dddddddddd....", ".ddDdddwwddddd..", ".dddddwwwwdddd..", "..dDddddddDdd...", "..d..d....d..d..", "..D..D....D..D.."};
inline const char* const B30[] = {"g.a.a...a.a.g...", ".aa.a...a.aa....", "..aaa...aaa.....", "....adddda......", "....ddeddedd....", ".....ddwwdd.....", "......dddd......", "..dddddddddd....", ".ddDdddwwddddd..", ".dddddwwwwdddd..", "..dDddddddDdd...", "...d..d..d..d...", "...D..D..D..D..."};
inline const Key K30[] = {{'d', 0xc8915a}, {'D', 0x9c6a3a}, {'w', 0xfff6f0}, {'a', 0x7a5a3a}, {'g', 0x93cb5c}};
// 31 무지개고래
inline const char* const A31[] = {"...r.y.g........", "....ryg.........", ".....b..........", "...bbbbbbb....bb", "..bbbbbbbbbb.bbb", ".bbebbbbbbbbbbb.", ".bbbbbbbbbbbbbb.", ".wwwwwwwwwwwbb..", "..wwwwwwwwww....", "...BBBBBBBB.....", "................", "................"};
inline const char* const B31[] = {"...r.y.g........", "....ryg.........", ".....b..........", "...bbbbbbb....bb", "..bbbbbbbbbb.bbb", ".bbebbbbbbbbbbb.", ".bbbbbbbbbbbbbb.", ".wwwwwwwwwwwbb..", "..wwwwwwwwww....", "...BBBBBBBB.....", "................", "................"};
inline const Key K31[] = {{'b', 0x6cc5e8}, {'B', 0x3f8fc0}, {'w', 0xe2fbf6}, {'r', 0xff9ac2}, {'y', 0xffe08a}, {'g', 0x9cf07a}};
// 32 달토끼
inline const char* const A32[] = {"..w...w...yy....", "..wW..wW...yY...", "..wW..wW...yY...", "..www.ww..yY....", ".wwwwwwww.......", ".wwewwweww......", ".wwwwpwwww......", "..wwwwwwww......", ".wwwWwwwwww.....", ".wwwwwwwwwww....", "..wwwwwwwww.....", "..ww....ww......", "................"};
inline const char* const B32[] = {"..w...w...yy....", "..wW..wW...yY...", "..wW..wW...yY...", "..www.ww..yY....", ".wwwwwwww.......", ".wwewwweww......", ".wwwwpwwww......", "..wwwwwwww......", ".wwwWwwwwww.....", ".wwwwwwwwwww....", "..wwwwwwwww.....", "...ww..ww.......", "................"};
inline const Key K32[] = {{'w', 0xfdfdf6}, {'W', 0xdfe6ef}, {'p', 0xf7998e}, {'y', 0xffe08a}, {'Y', 0xf5c542}};
// 33 불씨여우
inline const char* const A33[] = {"o..............", "oy......r...r..", "yoo....rRr.rRr.", ".oor...rrrrrrr.", "..rrr..rerrrer.", "..rRrr.rrwwwwr.", "...rrrrrrrwwr..", "....rRrrrrrrr..", ".....rrrrrrr...", "......r.r.r.r..", "......R.R.R.R.."};
inline const char* const B33[] = {"o..............", "oy......r...r..", "yoo....rRr.rRr.", ".oor...rrrrrrr.", "..rrr..rerrrer.", "..rRrr.rrwwwwr.", "...rrrrrrrwwr..", "....rRrrrrrrr..", ".....rrrrrrr...", ".......r.r.r.r.", ".......R.R.R.R."};
inline const Key K33[] = {{'r', 0xe2583f}, {'R', 0xa83b2c}, {'o', 0xffd25e}, {'y', 0xfff3c0}, {'w', 0xfff6f0}};
// 34 고목 정령
inline const char* const A34[] = {"...yGgyGg.......", "..gGygGygG......", ".ygGgyGgGgy.....", "..GgGgGgGg......", "...tttttt.......", "..tTtttTtt......", "..tlttttlt......", "..ttTtttTt......", "..tttTtttt......", ".tTttttttTt.....", "tt..t..t..tt....", "................"};
inline const char* const B34[] = {"...yGgyGg.......", "..gGygGygG......", ".ygGgyGgGgy.....", "..GgGgGgGg......", "...tttttt.......", "..tTtttTtt......", "..tlttttlt......", "..ttTtttTt......", "..tttTtttt......", ".tTttttttTt.....", ".tt.t..t.tt.....", "................"};
inline const Key K34[] = {{'g', 0x6fbf6a}, {'G', 0x3f8a4a}, {'y', 0xc6e77c}, {'t', 0x8a6a5c}, {'T', 0x5b4038}, {'l', 0xffe08a}};
// 35 반딧불
inline const char* const A35[] = {"..n....n......", "...n..n.......", ".ww.nn.ww.....", "wwWnnnnWww....", ".wnennnenw....", "..nnnnnnn.....", "..yyYyyYy.....", "..yYyyyYy.....", "...yyyyy......", "..n..n..n.....", ".............."};
inline const char* const B35[] = {"..n....n......", "...n..n.......", ".ww.nn.ww.....", "wwWnnnnWww....", ".wnennnenw....", "..nnnnnnn.....", "..yyYyyYy.....", "..yYyyyYy.....", "...yyyyy......", "...n..n..n....", ".............."};
inline const Key K35[] = {{'n', 0x3a2e28}, {'w', 0xe8f6ff}, {'W', 0xb8d8ec}, {'y', 0xf4ff9c}, {'Y', 0xd8ff5c}};
// 36 눈송이
inline const char* const A36[] = {"......c.......", "..c...c...c...", "...c.cwc.c....", "....cwwwc.....", "cccwwwwwwwccc.", "...wwewwew....", "....wwwww.....", "...c.cwc.c....", "..c...c...c...", "..............", ".............."};
inline const char* const B36[] = {"......c.......", "..c...c...c...", "...c.cwc.c....", "....cwwwc.....", "cccwwwwwwwccc.", "...wwewwew....", "....wwwww.....", "...c.cwc.c....", "..c...c...c...", "..............", ".............."};
inline const Key K36[] = {{'w', 0xfdfdfd}, {'c', 0xc2d6e4}, {'C', 0x8fa9bf}};
// 37 행운
inline const char* const A37[] = {"..gg...gg.....", ".gGgg.ggGg....", ".ggggYgggg....", "..ggYyYgg.....", ".ggggYgggg....", ".gGgg.ggGg....", "..gg.y.gg.....", "...wwywww.....", "..wwewwwew....", "..wwwwwwww....", "...wwwwww.....", "...w....w.....", ".............."};
inline const char* const B37[] = {"..gg...gg.....", ".gGgg.ggGg....", ".ggggYgggg....", "..ggYyYgg.....", ".ggggYgggg....", ".gGgg.ggGg....", "..gg.y.gg.....", "...wwywww.....", "..wwewwwew....", "..wwwwwwww....", "...wwwwww.....", "....w..w......", ".............."};
inline const Key K37[] = {{'g', 0x5cc45c}, {'G', 0x2e8a3e}, {'y', 0xffe08a}, {'Y', 0xf5c542}, {'w', 0xfff6f0}};
// 38 정원사
inline const char* const A38[] = {"....hhhhh.....", "..hhhrrrhhh...", ".hhhhhhhhhhhh.", "...ssssss.....", "..ssessesss...", "..sssssssss..m", "..gggggggggmmm", "..gGggggggg.m.", "...ggggggg....", "...s....s.....", ".............."};
inline const char* const B38[] = {"....hhhhh.....", "..hhhrrrhhh...", ".hhhhhhhhhhhh.", "...ssssss.....", "..ssessesss...", "..sssssssss..m", "..gggggggggmmm", "..gGggggggg.m.", "...ggggggg....", "....s..s......", ".............."};
inline const Key K38[] = {{'h', 0xe8c66a}, {'H', 0xb8963a}, {'r', 0xe2583f}, {'s', 0xf4e2bd}, {'S', 0xd9b994}, {'g', 0x56a04b}, {'G', 0x33703f}, {'m', 0x6a7078}};
// 39 무지개
inline const char* const A39[] = {"...rrrrrr.....", "..roooooor....", ".roy....yor...", "royg....gyor..", "..wwwwwwww....", ".wwewwwweww...", ".wbwwwwwwbw...", ".wwwwwwwwww...", "..vvvvvvvv....", "..w......w....", ".............."};
inline const char* const B39[] = {"...rrrrrr.....", "..roooooor....", ".roy....yor...", "royg....gyor..", "..wwwwwwww....", ".wwewwwweww...", ".wbwwwwwwbw...", ".wwwwwwwwww...", "..vvvvvvvv....", "...w....w.....", ".............."};
inline const Key K39[] = {{'r', 0xff9ac2}, {'o', 0xffc08a}, {'y', 0xffe08a}, {'g', 0x9cf07a}, {'b', 0x8fdcf7}, {'v', 0xc2a6ff}, {'w', 0xfff6f0}};

constexpr int kFirst = 20, kCount = 20;
inline const Def kDefs[kCount] = {
    {A20, B20, 9, K20, 6},
    {A21, B21, 9, K21, 4},
    {A22, B22, 10, K22, 4},
    {A23, B23, 9, K23, 4},
    {A24, B24, 12, K24, 5},
    {A25, B25, 10, K25, 6},
    {A26, B26, 10, K26, 4},
    {A27, B27, 11, K27, 4},
    {A28, B28, 11, K28, 5},
    {A29, B29, 10, K29, 5},
    {A30, B30, 13, K30, 5},
    {A31, B31, 12, K31, 6},
    {A32, B32, 13, K32, 5},
    {A33, B33, 11, K33, 5},
    {A34, B34, 12, K34, 6},
    {A35, B35, 11, K35, 5},
    {A36, B36, 11, K36, 3},
    {A37, B37, 13, K37, 5},
    {A38, B38, 11, K38, 8},
    {A39, B39, 11, K39, 7},
};
constexpr uint32_t kEye = 0x2a2230, kLid = 0x6b4f45;
} // namespace creature
