"""exe 아이콘(res/deskmoss.ico) 만들기 — 실제 게임 렌더에서 모스링 16×16 을 잘라 정수배로 키운다.

사용: 빌드한 뒤 `python tools/make_icon.py` (Pillow 필요). 창은 화면에 뜨지 않는다.
"""
import pathlib
import subprocess
import tempfile

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
BOX = (262, 20, 278, 36)  # 아래 스냅샷에서 모스링 새싹 끝~몸통 아래. 그림이 바뀌면 다시 맞춘다
SIZES = [16, 24, 32, 48, 64, 128, 256]


def frame(face: Image.Image, size: int) -> Image.Image:
    k = size // 16
    img = face.resize((16 * k, 16 * k), Image.NEAREST)
    out = Image.new("RGBA", (size, size))
    out.paste(img, ((size - 16 * k) // 2,) * 2)
    return out


with tempfile.TemporaryDirectory() as tmp:
    shot = pathlib.Path(tmp) / "icon.png"
    subprocess.run([ROOT / "build/DeskMoss.exe", f"--snapshot={shot}", "--garden=64", "--mosslings=1", "--day",
                    "--seed=3", "--ticks=4", "--scale=1"], check=True)
    face = Image.open(shot).convert("RGBA").crop(BOX)

frames = [frame(face, s) for s in SIZES]
target = ROOT / "res/deskmoss.ico"
frames[-1].save(target, format="ICO", sizes=[(s, s) for s in SIZES], append_images=frames[:-1])
print(target, target.stat().st_size, "bytes")
