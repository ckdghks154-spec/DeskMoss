"""Steam 캡슐 이미지 초안 — 게임 스프라이트(일반 모스링·희귀 생물)를 그대로 써서 규격 크기로 뽑는다.

  python tools/creatures/capsules.py   # docs/art/capsules/*.png + 한눈에 보는 overview.png

규격: Steamworks 'Store Graphical Assets'·'Library Assets' (2026-12-22 확인). 제출 전 한 번 더 확인할 것.
초안이다 — 최종 아트는 이 배치를 기준으로 손으로 다듬는다.
"""
import os
import random

from PIL import Image, ImageDraw

import commons
import creatures

OUT = os.path.join(commons.ROOT, "docs", "art", "capsules")

# (파일, 가로, 세로, 픽셀 배율, 배치) — 낮은 해상도로 그린 뒤 정수배 확대 (픽셀이 고르게)
SPECS = [
    ("header_capsule", 920, 430, 5, "wide"),
    ("small_capsule", 462, 174, 3, "small"),
    ("main_capsule", 1232, 706, 7, "wide"),
    ("vertical_capsule", 748, 896, 6, "tall"),
    ("library_capsule", 600, 900, 5, "tall"),
]

# 5×7 픽셀 글자 (제목에 필요한 것만)
FONT = {
    "D": ["1110.", "1..1.", "1...1", "1...1", "1...1", "1..1.", "1110."],
    "E": ["11111", "1....", "1....", "1111.", "1....", "1....", "11111"],
    "S": [".1111", "1....", "1....", ".111.", "....1", "....1", "1111."],
    "K": ["1...1", "1..1.", "1.1..", "11...", "1.1..", "1..1.", "1...1"],
    "M": ["1...1", "11.11", "1.1.1", "1.1.1", "1...1", "1...1", "1...1"],
    "O": [".111.", "1...1", "1...1", "1...1", "1...1", "1...1", ".111."],
}
SKY = [(0xbf, 0xe3, 0xf0), (0xcf, 0xea, 0xee), (0xdf, 0xf0, 0xe6), (0xee, 0xf3, 0xd9)]
TASKBAR = (0x24, 0x27, 0x30)
CREAM, INK = (0xff, 0xf8, 0xe6), (0x3e, 0x2b, 0x22)


def hexrgb(v):
    return (v >> 16, (v >> 8) & 255, v & 255)


def title(text, scale):
    """INK 외곽선 1px + 아래 그림자 1px + CREAM 글자. 위쪽 반은 밝게(입체감)"""
    w = len(text) * 7
    img = Image.new("RGBA", ((w + 4) * scale, (7 + 4) * scale), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    cells = []
    x0 = 0
    for ch in text:
        if ch != " ":
            for y, row in enumerate(FONT[ch]):
                cells += [(x0 + x, y) for x, c in enumerate(row) if c == "1"]
        x0 += 7 if ch != " " else 4
    put = lambda x, y, col: d.rectangle([(x + 2) * scale, (y + 2) * scale, (x + 3) * scale - 1, (y + 3) * scale - 1], fill=col)
    for x, y in cells:  # 외곽선
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1, 2) if dx == 0 else (-1, 0, 1):
                put(x + dx, y + dy, INK + (255,))
    for x, y in cells:
        put(x, y, (CREAM if y < 4 else (0xf4, 0xe2, 0xbd)) + (255,))
    return img.crop(img.getbbox())


def ground(w, h, pal, top):
    """작업표시줄 위 이끼 띠: 물결 표면 + 흙 + 꽃 몇 송이"""
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    px = img.load()
    rnd = random.Random(7)
    for x in range(w):
        s = top + round(1.2 * ((x * 7) % 11 > 6) + (1 if (x // 9) % 3 == 0 else 0))
        for y in range(s, h):
            d = y - s
            col = pal["mOl"] if d == 0 else pal["mHi"] if d == 1 else pal["mLi"] if d < 4 else pal["mMid"] if d < 7 else pal["mDk"] if d < 9 else pal["soil"]
            px[x, y] = hexrgb(col) + (255,)
        if rnd.random() < .07 and s > 2:  # 작은 꽃
            px[x, s - 1] = (0xff, 0xd2, 0x5e, 255)
            px[x, s - 2] = (0xf6, 0xa3, 0xc3, 255) if x % 2 else (0xff, 0xff, 0xff, 255)
    return img


def sprites():
    pal, moss = commons.palette()
    hs, keys = commons.heads(pal, moss)
    var = commons.variants()
    common = [commons.compose(commons.mossling(pal, moss, var[n - 1]), commons.head_pix(r, keys, pal["bOl"])) for n, _, r in hs]
    common = [im.crop(im.getbbox()) for im in common]
    rare = {c["id"]: creatures.render(c, creatures.frames(c)[0], scale=1) for c in creatures.CREATURES}
    return pal, common, rare


def scene(W, H, scale, layout, pal, common, rare):
    w, h = -(-W // scale), -(-H // scale)
    img = Image.new("RGBA", (w, h), (0, 0, 0, 255))
    d = ImageDraw.Draw(img)
    for i, col in enumerate(SKY):  # 계단식 하늘 (픽셀 그림 느낌, 그라디언트 대신)
        d.rectangle([0, h * i // len(SKY), w, h], fill=col + (255,))
    rnd = random.Random(w * 31 + h)
    for _ in range(w * h // 900):  # 이슬 방울
        x, y = rnd.randrange(w), rnd.randrange(h // 2)
        d.point((x, y), fill=(0xff, 0xff, 0xff, 255))
        d.point((x, y + 1), fill=(0x8f, 0xdc, 0xf7, 255))
    tb = max(4, h // 16)
    d.rectangle([0, h - tb, w, h], fill=TASKBAR + (255,))
    gh = min(16, max(10, h // 6))
    top = h - tb - gh
    img.alpha_composite(ground(w, gh, pal, 3), (0, top))
    surface = top + 3

    # 출연진: 가운데 전설 하나, 양옆 일반, 희귀 섞기 — 화면 폭에 따라 수를 줄인다
    cast = [common[0], rare[21], common[6], rare[32], common[3], rare[24], common[8], common[13]]
    if layout == "small":
        cast = [common[0], rare[32], common[6]]
    elif layout == "tall":  # 세로는 좁으니 셋을 2배로
        cast = [im.resize((im.width * 2, im.height * 2), Image.NEAREST) for im in (common[6], rare[32], common[0])]
    total = sum(s.width for s in cast) + 3 * (len(cast) - 1)
    x = (w - total) // 2
    for s in cast:
        img.alpha_composite(s, (x, surface - s.height + 2))
        x += s.width + 3

    t = title("DESK MOSS", 2 if layout != "small" or h > 50 else 1)
    if layout == "tall":  # 세로는 두 줄
        a, b = title("DESK", 3), title("MOSS", 3)
        y = h // 6
        img.alpha_composite(a, ((w - a.width) // 2, y))
        img.alpha_composite(b, ((w - b.width) // 2, y + a.height + 2))
    elif layout == "small":
        img.alpha_composite(t, ((w - t.width) // 2, max(2, (top - t.height) // 2 - 6)))
    else:
        img.alpha_composite(t, ((w - t.width) // 2, max(3, (top - t.height) // 3)))
    return img.resize((w * scale, h * scale), Image.NEAREST).crop((0, 0, W, H)).convert("RGB")


def hero(pal, common, rare):
    """라이브러리 히어로 3840×1240: 글자 금지, 가운데 860×380 안전 영역에 주인공 셋 (창 크기에 따라 가장자리가 잘린다)"""
    W, H, scale = 3840, 1240, 10
    w, h = W // scale, H // scale  # 384×124, 안전 영역 86×38 (x 149~235, y 43~81)
    img = Image.new("RGBA", (w, h), (0, 0, 0, 255))
    d = ImageDraw.Draw(img)
    for i, col in enumerate(SKY):
        d.rectangle([0, h * i // len(SKY), w, h], fill=col + (255,))
    rnd = random.Random(11)
    for _ in range(60):
        x, y = rnd.randrange(w), rnd.randrange(h // 2)
        d.point((x, y), fill=(0xff, 0xff, 0xff, 255))
        d.point((x, y + 1), fill=(0x8f, 0xdc, 0xf7, 255))
    top = 76
    d.rectangle([0, top + 12, w, h], fill=TASKBAR + (255,))  # 흙 대신 작업표시줄 — 게임이 사는 자리
    img.alpha_composite(ground(w, 14, pal, 3), (0, top))
    surface = top + 3

    def row(cast, cx, gap):
        x = cx - (sum(c.width for c in cast) + gap * (len(cast) - 1)) // 2
        for c in cast:
            img.alpha_composite(c, (x, surface - c.height + 2))
            x += c.width + gap

    row([common[0], rare[32], common[6]], w // 2, 2)                     # 안전 영역 안
    row([common[3], rare[21], common[8]], w // 2 - 110, 6)                # 넓은 화면에서만 보이는 양옆
    row([rare[24], common[13], common[4]], w // 2 + 110, 6)
    return img.resize((W, H), Image.NEAREST).convert("RGB")


def logo():
    """라이브러리 로고: 가로 1280, 투명 배경, 글자는 제목만"""
    t = title("DESK MOSS", 1)
    k = 1280 // t.width
    t = t.resize((t.width * k, t.height * k), Image.NEAREST)
    out = Image.new("RGBA", (1280, t.height), (0, 0, 0, 0))
    out.alpha_composite(t, ((1280 - t.width) // 2, 0))
    return out


def main():
    os.makedirs(OUT, exist_ok=True)
    pal, common, rare = sprites()
    pal = {k: v for k, v in pal.items()}
    shots = []
    for name, W, H, scale, layout in SPECS:
        im = scene(W, H, scale, layout, pal, common, rare)
        assert im.size == (W, H), (name, im.size)
        im.save(os.path.join(OUT, name + ".png"))
        shots.append((name, im))
    im = hero(pal, common, rare)
    assert im.size == (3840, 1240)
    im.save(os.path.join(OUT, "library_hero.png"))
    shots.append(("library_hero", im))
    lg = logo()
    assert lg.width == 1280 and lg.mode == "RGBA" and lg.getpixel((0, 0))[3] == 0
    lg.save(os.path.join(OUT, "library_logo.png"))
    ov = Image.new("RGB", (2560, 1950), (30, 32, 36))
    x = y = 20
    for name, im in shots:
        k = min(1, 600 / im.height)
        t = im.resize((int(im.width * k), int(im.height * k)), Image.LANCZOS)
        if x + t.width > ov.width:
            x, y = 20, y + 620
        ov.paste(t, (x, y))
        ImageDraw.Draw(ov).text((x, y + t.height + 4), f"{name} {im.width}x{im.height}", fill=(220, 220, 220))
        x += t.width + 20
    ov.crop((0, 0, ov.width, y + 640)).save(os.path.join(OUT, "overview.png"))
    print("ok", len(shots))


if __name__ == "__main__":
    main()
