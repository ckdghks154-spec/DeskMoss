"""희귀·전설·히든 모스링 20종 외형 (docs/design/mossling-gacha-growth.md 2.2).

일반 모스링과 달리 몸 전체가 다른 생물이다. 한 종류 = 몸(body) + 발 두 프레임(legsA/legsB).
- 글자 '.' 은 투명, 'e' 는 눈(잘 때는 감은 눈 색으로 바뀜), 나머지는 종류별 keys 의 색.
- 외곽선은 게임 쪽 bake() 가 바깥에 1px 두른다 → 그림은 18×18 안에 들어가야 20×20 칸에 맞는다.

실행:
  python tools/creatures/creatures.py           # docs/art/creatures-sheet.png 미리보기 (낮·밤·잠)
  python tools/creatures/creatures.py --header  # src/creature_sprites.h 생성
"""
import os
import sys

EYE = "2a2230"      # 눈
LID = "6b4f45"      # 감은 눈 (잘 때)
OUTLINE = "3e2b22"  # 게임의 pal::bOl 과 같은 외곽선

CREATURES = [
    # ── 희귀 10 (gacha 20~29) ──
    dict(id=20, name="이끼거북", keys=dict(y="c6e77c", g="6fbf6a", G="3f8a4a", s="e8d29a", S="b39a5a", h="ffffff"),
         body=["...yyyyy.....",
               "..yggGggy.....",
               ".ygGgggGgy.ss.",
               ".ggggGggggsehs",
               "ygGgggggGgssss",
               "gggGgggGgggSS.",
               "GGGGGGGGGGGG.."],
         legsA=[".SS...SS.....", ".SS...SS....."], legsB=["..SS...SS....", "..SS...SS...."]),
    dict(id=21, name="구름양", keys=dict(w="fdfdf6", W="dfe6ef", f="4a3f48", F="6b5d66", e=EYE),
         body=["..wWw.wWw.....",
               ".wwwwwwwwww...",
               "wwWwwwwwWwwff.",
               "wwwwwwWwwwfeff",
               "wWwwwwwwwwffFf",
               ".wwwWwwwwww...",
               "..wwwwwwww...."],
         legsA=["..f..f.f..f...", "..f..f.f..f..."], legsB=["...f..f..f.f..", "...f..f..f.f.."]),
    dict(id=22, name="이슬여우", keys=dict(b="8fdcf7", B="4aa3d6", w="e2fbf6", n="1d3a56", e=EYE),
         body=["........b...b.",
               ".......bBb.bBb",
               "BB.....bbbbbbb",
               "bBb....bebbebn",
               "bbBb..bbwwwwb.",
               ".bbbbbbbbwwb..",
               "..bBbbbbbbbb..",
               "...bbbbbbbb..."],
         legsA=["...b.b..b.b...", "...B.B..B.B..."], legsB=["....b.b..b.b..", "....B.B..B.B.."]),
    dict(id=23, name="두더지", keys=dict(m="8a6a5c", M="6b4f45", p="f7998e", c="e8d29a", e=EYE),
         body=["...mmmmmm....",
               "..mmmmmmmm...",
               ".mmmMmmmmmm..",
               ".mmmmmmmemmp.",
               "mmMmmmmmmmmpp",
               "mmmmmmmmmmmm.",
               ".mmmmMmmmmm.."],
         legsA=[".cc.....cc...", "............."], legsB=["..cc...cc....", "............."]),
    dict(id=24, name="버들부엉이", keys=dict(o="b08a5c", O="7a5a3a", w="f4e8cf", y="ffd25e", g="93cb5c", e=EYE),
         body=["g..........g.",
               "gg.ooooooo.gg.",
               ".gooooooooog..",
               ".owwwwowwwwo..",
               ".owyewowyewo..",
               ".owwwwowwwwo..",
               ".ooooyyyoooo..",
               ".oOwwwwwwwOo..",
               "..oOwwwwwOo...",
               "...ooooooo...."],
         legsA=["....y...y.....", "............."], legsB=["....y...y.....", "............."]),
    dict(id=25, name="연잎개구리", keys=dict(l="52a052", L="2e6c4e", f="93cb5c", F="6fbf6a", w="ffffff", p="f590b4", e=EYE),
         body=["..LllllllL....",
               ".LlllpllllL...",
               "..ffw...wff...",
               ".ffwew.wewff..",
               ".fffffffffff..",
               "fFffffffffFff.",
               "fffpppppppfff.",
               ".fffffffffff.."],
         legsA=["ff.f.....f.ff.", "............."], legsB=[".ff.f...f.ff..", "............."]),
    dict(id=26, name="솜털햄스터", keys=dict(o="f2a44c", O="d2723a", w="fff6f0", p="f590b4", e=EYE),
         body=["..oo....oo....",
               ".opoooooopo...",
               ".oooooooooo...",
               "ooweoooowewo..",
               "oowwwwwwwwwo..",
               "oowwppwwwwoo..",
               ".oowwwwwwoo...",
               "..oooooooo...."],
         legsA=["..ww....ww....", "............."], legsB=["...ww..ww.....", "............."]),
    dict(id=27, name="잎새", keys=dict(g="6fbf6a", G="3f8a4a", y="c6e77c", w="fff6f0", e=EYE),
         body=[".....yy.......",
               "....yggg......",
               "...ygggGgg....",
               "..ygGgggGggg..",
               ".ygwegggwegg..",
               ".ggGggggGgggg.",
               "..gggGgggGgg..",
               "...ggggGggg...",
               ".....GGG......"],
         legsA=["....G...G.....", "....G...G....."], legsB=[".....G.G......", ".....G.G......"]),
    dict(id=28, name="호박벌", keys=dict(y="f5c542", Y="ffe89a", n="3a2e28", w="e8f6ff", W="b8d8ec", e=EYE),
         body=["..n.......n...",
               "...n.ww.wn....",
               "...wwWwwWww...",
               "..yyyyyyyyyy..",
               ".yyeyyyyyeyyn.",
               ".nnnnnnnnnnnn.",
               ".yyyYyyyyYyyy.",
               ".nnnnnnnnnnnn.",
               "..yyyyyyyyyy.."],
         legsA=["...n..n..n....", "............."], legsB=["....n..n..n...", "............."]),
    dict(id=29, name="수정달팽이", keys=dict(c="c2f2e6", C="76d3c4", u="3f9e9a", s="f4e2bd", S="d9b994", e=EYE),
         body=["...cCc........",
               "..cCcuCc......",
               ".cCuccCuc.....",
               ".CcCuuCcC..s.s",
               ".cuCccCuc..s.s",
               "..cCuCcC..sss.",
               "...cCcc..sesss",
               "ssssssssssssss"],
         legsA=[".SSSSSSSSSSSS.", "............."], legsB=["SSSSSSSSSSSS..", "............."]),
    # ── 전설 5 (30~34) ──
    dict(id=30, name="숲의 사슴", keys=dict(d="c8915a", D="9c6a3a", w="fff6f0", a="7a5a3a", g="93cb5c", e=EYE),
         body=["g.a.a...a.a.g...",
               ".aa.a...a.aa....",
               "..aaa...aaa.....",
               "....adddda......",
               "....ddeddedd....",
               ".....ddwwdd.....",
               "......dddd......",
               "..dddddddddd....",
               ".ddDdddwwddddd..",
               ".dddddwwwwdddd..",
               "..dDddddddDdd..."],
         legsA=["..d..d....d..d..", "..D..D....D..D.."], legsB=["...d..d..d..d...", "...D..D..D..D..."]),
    dict(id=31, name="무지개고래", keys=dict(b="6cc5e8", B="3f8fc0", w="e2fbf6", r="ff9ac2", y="ffe08a", g="9cf07a", e=EYE),
         body=["...r.y.g........",
               "....ryg.........",
               ".....b..........",
               "...bbbbbbb....bb",
               "..bbbbbbbbbb.bbb",
               ".bbebbbbbbbbbbb.",
               ".bbbbbbbbbbbbbb.",
               ".wwwwwwwwwwwbb..",
               "..wwwwwwwwww....",
               "...BBBBBBBB....."],
         legsA=["................", "................"], legsB=["................", "................"]),
    dict(id=32, name="달토끼", keys=dict(w="fdfdf6", W="dfe6ef", p="f7998e", y="ffe08a", Y="f5c542", e=EYE),
         body=["..w...w...yy....",
               "..wW..wW...yY...",
               "..wW..wW...yY...",
               "..www.ww..yY....",
               ".wwwwwwww.......",
               ".wwewwweww......",
               ".wwwwpwwww......",
               "..wwwwwwww......",
               ".wwwWwwwwww.....",
               ".wwwwwwwwwww....",
               "..wwwwwwwww....."],
         legsA=["..ww....ww......", "................"], legsB=["...ww..ww.......", "................"]),
    dict(id=33, name="불씨여우", keys=dict(r="e2583f", R="a83b2c", o="ffd25e", y="fff3c0", w="fff6f0", e=EYE),
         body=["o..............",
               "oy......r...r..",
               "yoo....rRr.rRr.",
               ".oor...rrrrrrr.",
               "..rrr..rerrrer.",
               "..rRrr.rrwwwwr.",
               "...rrrrrrrwwr..",
               "....rRrrrrrrr..",
               ".....rrrrrrr..."],
         legsA=["......r.r.r.r..", "......R.R.R.R.."], legsB=[".......r.r.r.r.", ".......R.R.R.R."]),
    dict(id=34, name="고목 정령", keys=dict(g="6fbf6a", G="3f8a4a", y="c6e77c", t="8a6a5c", T="5b4038", l="ffe08a"),
         body=["...yGgyGg.......",
               "..gGygGygG......",
               ".ygGgyGgGgy.....",
               "..GgGgGgGg......",
               "...tttttt.......",
               "..tTtttTtt......",
               "..tlttttlt......",
               "..ttTtttTt......",
               "..tttTtttt......",
               ".tTttttttTt....."],
         legsA=["tt..t..t..tt....", "................"], legsB=[".tt.t..t.tt.....", "................"]),
    # ── 히든 5 (35~39) ──
    dict(id=35, name="반딧불", keys=dict(n="3a2e28", w="e8f6ff", W="b8d8ec", y="f4ff9c", Y="d8ff5c", e=EYE),
         body=["..n....n......",
               "...n..n.......",
               ".ww.nn.ww.....",
               "wwWnnnnWww....",
               ".wnennnenw....",
               "..nnnnnnn.....",
               "..yyYyyYy.....",
               "..yYyyyYy.....",
               "...yyyyy......"],
         legsA=["..n..n..n.....", "............."], legsB=["...n..n..n....", "............."]),
    dict(id=36, name="눈송이", keys=dict(w="fdfdfd", c="c2d6e4", C="8fa9bf", e=EYE),
         body=["......c.......",
               "..c...c...c...",
               "...c.cwc.c....",
               "....cwwwc.....",
               "cccwwwwwwwccc.",
               "...wwewwew....",
               "....wwwww.....",
               "...c.cwc.c....",
               "..c...c...c..."],
         legsA=["..............", ".............."], legsB=["..............", ".............."]),
    dict(id=37, name="행운", keys=dict(g="5cc45c", G="2e8a3e", y="ffe08a", Y="f5c542", w="fff6f0", e=EYE),
         body=["..gg...gg.....",
               ".gGgg.ggGg....",
               ".ggggYgggg....",
               "..ggYyYgg.....",
               ".ggggYgggg....",
               ".gGgg.ggGg....",
               "..gg.y.gg.....",
               "...wwywww.....",
               "..wwewwwew....",
               "..wwwwwwww....",
               "...wwwwww....."],
         legsA=["...w....w.....", "............."], legsB=["....w..w......", "............."]),
    dict(id=38, name="정원사", keys=dict(h="e8c66a", H="b8963a", r="e2583f", s="f4e2bd", S="d9b994", g="56a04b", G="33703f", m="6a7078", e=EYE),
         body=["....hhhhh.....",
               "..hhhrrrhhh...",
               ".hhhhhhhhhhhh.",
               "...ssssss.....",
               "..ssessesss...",
               "..sssssssss..m",
               "..gggggggggmmm",
               "..gGggggggg.m.",
               "...ggggggg...."],
         legsA=["...s....s.....", "............."], legsB=["....s..s......", "............."]),
    dict(id=39, name="무지개", keys=dict(r="ff9ac2", o="ffc08a", y="ffe08a", g="9cf07a", b="8fdcf7", v="c2a6ff", w="fff6f0", e=EYE),
         body=["...rrrrrr.....",
               "..roooooor....",
               ".roy....yor...",
               "royg....gyor..",
               "..wwwwwwww....",
               ".wwewwwweww...",
               ".wbwwwwwwbw...",
               ".wwwwwwwwww...",
               "..vvvvvvvv...."],
         legsA=["..w......w....", "............."], legsB=["...w....w.....", "............."]),
]


def frames(c):
    """(이름, 행) 목록: 서기·걷기 두 프레임. 너비는 가장 긴 줄에 맞춰 오른쪽을 투명으로 채운다"""
    w = max(len(r) for r in c["body"] + c["legsA"] + c["legsB"])
    pad = lambda rows: [r.ljust(w, ".") for r in rows]
    return [pad(c["body"] + c["legsA"]), pad(c["body"] + c["legsB"])]


def check():
    for c in CREATURES:
        for rows in frames(c):
            h, w = len(rows), len(rows[0])
            assert w <= 18 and h <= 18, (c["name"], w, h)
            for r in rows:
                for ch in r:
                    assert ch == "." or ch == "e" or ch in c["keys"], (c["name"], ch)
    assert [c["id"] for c in CREATURES] == list(range(20, 40))


def rgb(hexs):
    v = int(hexs, 16)
    return (v >> 16, (v >> 8) & 255, v & 255, 255)


def render(c, rows, sleep=False, night=False, scale=4):
    from PIL import Image
    h, w = len(rows) + 2, len(rows[0]) + 2
    px = [[None] * w for _ in range(h)]
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch == ".":
                continue
            col = (LID if sleep else EYE) if ch == "e" else c["keys"][ch]
            px[y + 1][x + 1] = rgb(col)
    filled = [[v is not None for v in row] for row in px]  # 원본 기준으로 외곽선 (번짐 방지)
    for y in range(h):  # 바깥 외곽선 1px
        for x in range(w):
            if not filled[y][x] and any(0 <= y + dy < h and 0 <= x + dx < w and filled[y + dy][x + dx]
                                        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0))):
                px[y][x] = "OL"
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    for y in range(h):
        for x in range(w):
            v = px[y][x]
            if v == "OL":
                v = rgb(OUTLINE)
            if v and night:  # 게임의 nightSoft 와 비슷하게
                v = (int(v[0] * .68 + 6), int(v[1] * .7 + 12), int(v[2] * .78 + 34), 255)
            if v:
                img.putpixel((x, y), v)
    return img.resize((w * scale, h * scale), Image.NEAREST)


def sheet(path):
    from PIL import Image, ImageDraw
    cell, scale = 22 * 4, 4
    rows_bg = [((214, 230, 240), False, False), ((214, 230, 240), False, True), ((40, 48, 70), True, False)]
    img = Image.new("RGBA", (cell * 2 * 10 + 20, (cell + 6) * 2 * 3 + 40), (120, 130, 140, 255))
    d = ImageDraw.Draw(img)
    for i, c in enumerate(CREATURES):
        col, half = i % 10, i // 10
        fA, fB = frames(c)
        for r, (bg, night, sleep) in enumerate(rows_bg):
            oy = 20 + (half * 3 + r) * (cell + 6)
            ox = 10 + col * cell * 2
            d.rectangle([ox, oy, ox + cell * 2 - 2, oy + cell], fill=bg + (255,))
            for k, rows in enumerate((fA, fB if not sleep else fA)):
                im = render(c, rows, sleep=sleep, night=night, scale=scale)
                img.alpha_composite(im, (ox + k * cell + (cell - im.width) // 2, oy + cell - im.height - 2))
    img.save(path)


def header(path):
    out = ["#pragma once",
           "// 희귀·전설·히든 모스링 20종 외형 — tools/creatures/creatures.py 가 만든다. 손으로 고치지 말 것.",
           "// 한 종류 = 서기·걷기 두 프레임. 'e' 는 눈(잘 때 감은 눈), 나머지 글자는 그 종류의 색표.",
           "#include <cstdint>", "", "namespace creature {",
           "struct Key { char ch; uint32_t rgb; };",
           "struct Def { const char* const* a; const char* const* b; int rows; const Key* keys; int nkeys; };", ""]
    defs = []
    for c in CREATURES:
        fA, fB = frames(c)
        n = c["id"]
        out.append(f"// {n} {c['name']}")
        out.append(f"inline const char* const A{n}[] = {{" + ", ".join(f'"{r}"' for r in fA) + "};")
        out.append(f"inline const char* const B{n}[] = {{" + ", ".join(f'"{r}"' for r in fB) + "};")
        keys = ", ".join(f"{{'{k}', 0x{v}}}" for k, v in c["keys"].items() if k != "e")
        out.append(f"inline const Key K{n}[] = {{{keys}}};")
        nk = sum(1 for k in c["keys"] if k != "e")
        defs.append(f"    {{A{n}, B{n}, {len(fA)}, K{n}, {nk}}},")
    out += ["", "constexpr int kFirst = 20, kCount = 20;", "inline const Def kDefs[kCount] = {"] + defs + ["};",
            f"constexpr uint32_t kEye = 0x{EYE}, kLid = 0x{LID};", "} // namespace creature", ""]
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))


if __name__ == "__main__":
    check()
    root = os.path.join(os.path.dirname(__file__), "..", "..")
    if "--header" in sys.argv:
        header(os.path.join(root, "src", "creature_sprites.h"))
    else:
        sheet(os.path.join(root, "docs", "art", "creatures-sheet.png"))
    print("ok")
