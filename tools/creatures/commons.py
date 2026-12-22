"""일반 모스링 13~20번(공통 몸 + 머리 장식) 미리보기 시트. 1~12번은 src/moss_styles.h 라 게임 스냅샷(--snapshot --mosslings=12)으로 본다.

게임 코드를 그대로 읽는다 — 머리 장식·색은 src/art_species.cpp, 팔레트는 src/palette.h, 몸은 art_moss.cpp make_mossling 을 옮긴 것.
머리 장식을 고칠 땐 src/art_species.cpp 의 k13~k20 을 고치고 이 스크립트로 확인한다.

  python tools/creatures/commons.py   # docs/art/commons-sheet.png (윗줄 낮, 아랫줄 밤)
"""
import math
import os
import re

ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
S = 20
FRINGE = [0, 0, 0, .2, .5, .3, .6, .4, .7, .5, .5, .7, .4, .6, .3, .5, .2, 0, 0, 0]


def read(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8") as f:
        return f.read()


def palette():
    src = read("src/palette.h")
    pal = {m.group(1): int(m.group(2), 16) for m in re.finditer(r"(\w+) = rgb\(0x([0-9a-fA-F]{6})", src)}
    block = src[src.index("moss[4][4]"):]
    block = block[:block.index("};")]
    vals = [int(v, 16) for v in re.findall(r"rgb\(0x([0-9a-fA-F]{6})\)", block)]
    moss = [vals[i * 4:i * 4 + 4] for i in range(4)]
    return pal, moss


def heads(pal, moss):
    src = read("src/art_species.cpp")
    local = {m.group(1): int(m.group(2), 16) for m in re.finditer(r"(k\w+) = pal::rgb\(0x([0-9a-fA-F]{6})\)", src)}
    keys = {}
    kb = src[src.index("const Key kKeys[]"):]
    kb = kb[:kb.index("};")]
    for ch, ref in re.findall(r"\{'(.)',\s*([^}]+)\}", kb):
        ref = ref.strip()
        m = re.match(r"pal::moss\[(\d)\]\[(\d)\]", ref)
        if m:
            keys[ch] = moss[int(m.group(1))][int(m.group(2))]
        elif ref.startswith("pal::"):
            keys[ch] = pal[ref[5:]]
        else:
            keys[ch] = local[ref]
    out = []
    for m in re.finditer(r"const char\* const k(\d\d)\[\] = \{([^}]*)\};\s*//\s*(\S+)", src):
        out.append((int(m.group(1)), m.group(3), re.findall(r'"([^"]*)"', m.group(2))))
    out.sort()
    return out, keys


def variants():
    src = read("src/gacha.cpp")
    block = src[src.index("kVariant[kSpecies]"):]
    block = block[block.index("{") + 1:block.index("};")]
    return [int(v) for v in re.findall(r"-?\d+", block)]


def rgba(v):
    return (v >> 16, (v >> 8) & 255, v & 255, 255)


def mossling(pal, moss, variant):
    """art_moss.cpp make_mossling (새싹 없음, 눈 뜸, 기본 자세)"""
    v = moss[variant & 3]
    px = [[None] * S for _ in range(S)]
    cat = [[0] * S for _ in range(S)]
    rx, ry, cx = 6.0, 5.2, 9.5
    cy = 17 - ry
    for y in range(S):
        for x in range(S):
            nx, ny = (x + .5 - cx) / rx, (y + .5 - cy) / ry
            r, a = math.hypot(nx, ny), math.atan2(ny, nx)
            if r > 1 + (0.09 * math.sin(a * 7 + 1) if ny < 0 else 0):
                continue
            dl = nx * 0.55 + ny * 0.75
            if ny < -0.25 + FRINGE[x] * 0.5 or (abs(nx) > 0.78 and ny < 0.45):
                c = v[0] if dl < -0.6 else v[1] if dl < -0.1 else v[2] if dl < 0.45 else v[3]
                if c == v[2] and (x * 3 + y * 5) % 7 == 0:
                    c = v[3]
                if c == v[1] and (x + y * 2) % 5 == 0:
                    c = v[0]
                px[y][x], cat[y][x] = c, 1
            else:
                c = pal["bHi"] if dl < -0.1 else pal["bBase"] if dl < 0.25 else pal["bSh"] if dl < 0.75 else pal["bDeep"]
                px[y][x], cat[y][x] = c, 2
    ey = next(y for y in range(S) if cat[y][9] == 2)
    for ex in (7, 11):
        px[ey][ex], px[ey][ex + 1], px[ey + 1][ex], px[ey + 1][ex + 1] = pal["eyeHi"], pal["eye"], pal["eye"], pal["eye"]
    px[ey + 2][6], px[ey + 2][13], px[ey + 2][9] = pal["blush"], pal["blush"], pal["mouth"]
    px[17][7], px[17][8], px[17][11], px[17][12] = pal["bSh"], pal["bDeep"], pal["bDeep"], pal["bSh"]
    filled = [[c is not None for c in row] for row in px]
    for y in range(S):
        for x in range(S):
            if not filled[y][x] and any(0 <= y + dy < S and 0 <= x + dx < S and filled[y + dy][x + dx]
                                        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0))):
                px[y][x] = pal["bOl"]
    return px


def head_pix(rows, keys, ol):
    w, h = len(rows[0]) + 2, len(rows) + 2
    px = [[None] * w for _ in range(h)]
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch != ".":
                px[y + 1][x + 1] = keys[ch]
    filled = [[c is not None for c in row] for row in px]
    for y in range(h):
        for x in range(w):
            if not filled[y][x] and any(0 <= y + dy < h and 0 <= x + dx < w and filled[y + dy][x + dx]
                                        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0))):
                px[y][x] = ol
    return px


def compose(body, head):
    """art_species.cpp draw_species_head: 몸 칸 기준 x = 10 - w/2, y = 9 - h"""
    from PIL import Image
    img = Image.new("RGBA", (S + 8, S + 10), (0, 0, 0, 0))
    ox, oy = 4, 10
    for y in range(S):
        for x in range(S):
            if body[y][x] is not None:
                img.putpixel((ox + x, oy + y), rgba(body[y][x]))
    hw, hh = len(head[0]), len(head)
    hx, hy = 10 - hw // 2, 9 - hh
    for y in range(hh):
        for x in range(hw):
            if head[y][x] is not None and 0 <= ox + hx + x < img.width and 0 <= oy + hy + y < img.height:
                img.putpixel((ox + hx + x, oy + hy + y), rgba(head[y][x]))
    return img


def night(img):
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            if a:
                px[x, y] = (int(r * .68 + 6), int(g * .7 + 12), int(b * .78 + 34), a)
    return img


def main():
    from PIL import Image, ImageDraw
    pal, moss = palette()
    hs, keys = heads(pal, moss)
    var = variants()
    scale, cw = 5, (S + 8) * 5
    sheet = Image.new("RGBA", (cw * 10 + 20, ((S + 10) * scale + 8) * 2 + 16), (120, 130, 140, 255))
    d = ImageDraw.Draw(sheet)
    for i, (num, name, rows) in enumerate(hs):
        img = compose(mossling(pal, moss, var[num - 1]), head_pix(rows, keys, pal["bOl"]))
        for r, (bg, nt) in enumerate((((214, 230, 240), False), ((40, 48, 70), True))):
            row = (i // 10) * 2 + r
            ox, oy = 10 + (i % 10) * cw, 8 + row * ((S + 10) * scale + 8)
            d.rectangle([ox, oy, ox + cw - 4, oy + (S + 10) * scale], fill=bg + (255,))
            im = night(img.copy()) if nt else img
            sheet.alpha_composite(im.resize((im.width * scale, im.height * scale), Image.NEAREST), (ox, oy))
    out = os.path.join(ROOT, "docs", "art", "commons-sheet.png")
    sheet.save(out)
    print("ok", len(hs))


if __name__ == "__main__":
    main()
