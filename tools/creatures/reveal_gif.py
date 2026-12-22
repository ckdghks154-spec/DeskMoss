"""씨앗 뽑기 연출 움짤 (상점 긴 설명에 넣는 용도).

프레임은 실제 게임 렌더: tools/store-shots.ps1 -Frames (또는 CI 아티팩트 store-shots/frames).
  python tools/creatures/reveal_gif.py <frames 폴더>   # docs/art/store-shots/reveal.gif
"""
import glob
import os
import sys

from PIL import Image

ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
SKY = (0xcf, 0xe6, 0xf2, 255)
TICK_MS = 125  # 게임 로직 8Hz 와 같은 속도
HOLD_MS = 1500


def main(src):
    files = sorted(glob.glob(os.path.join(src, "reveal-*.png")))
    if not files:
        sys.exit(f"프레임 없음: {src}")
    frames = [Image.open(f).convert("RGBA") for f in files]
    box = frames[0].getbbox()
    for im in frames[1:]:
        b = im.getbbox()
        box = (min(box[0], b[0]), min(box[1], b[1]), max(box[2], b[2]), max(box[3], b[3]))
    out = []
    for im in frames:
        bg = Image.new("RGBA", (box[2] - box[0] + 16, box[3] - box[1] + 8), SKY)
        bg.alpha_composite(im.crop(box), (8, 8))
        out.append(bg.convert("RGB").quantize(colors=128, method=Image.Quantize.MEDIANCUT))
    dest = os.path.join(ROOT, "docs", "art", "store-shots", "reveal.gif")
    durations = [TICK_MS] * (len(out) - 1) + [HOLD_MS]
    out[0].save(dest, save_all=True, append_images=out[1:], duration=durations, loop=0, optimize=True)
    print("ok", len(out), "frames", os.path.getsize(dest) // 1024, "KB")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "docs", "art", "store-shots", "frames"))
