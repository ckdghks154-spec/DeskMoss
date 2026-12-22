"""실제 exe 를 '보이지 않는 별도 데스크톱'에서 돌려 확인한다 — 내 화면에는 아무것도 안 뜬다.

개발용 인자(--hidden 등)는 저장을 끄므로, 저장·창 자리·Windows 종료 처리는 이 방법으로만 자동 확인할 수 있다.
진짜 세이브는 건드리지 않는다 (APPDATA 를 임시 폴더로 바꿔서 실행).
사용: 빌드한 뒤 `python tools/real_run_test.py [--measure 초]`   게임이 켜져 있으면 먼저 끈다.
"""
import argparse
import ctypes
import ctypes.wintypes as w
import json
import os
import pathlib
import sys
import tempfile
import threading
import time
import traceback

EXE = pathlib.Path(__file__).resolve().parent.parent / "build/DeskMoss.exe"
u, k, ps = (ctypes.WinDLL(n, use_last_error=True) for n in ("user32", "kernel32", "psapi"))
u.CreateDesktopW.restype = w.HANDLE
u.SetThreadDesktop.argtypes = [w.HANDLE]
u.SendMessageTimeoutW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM, w.UINT, w.UINT, ctypes.c_void_p]
u.SetWindowPos.argtypes = [w.HWND, w.HWND] + [ctypes.c_int] * 4 + [w.UINT]
for f in (k.TerminateProcess, k.WaitForSingleObject):
    f.argtypes = [w.HANDLE, w.DWORD]
k.GetProcessTimes.argtypes = [w.HANDLE] + [ctypes.c_void_p] * 4
ps.GetProcessMemoryInfo.argtypes = [w.HANDLE, ctypes.c_void_p, w.DWORD]
ENUM = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
u.EnumDesktopWindows.argtypes = [w.HANDLE, ENUM, w.LPARAM]
WM_CLOSE, WM_ENDSESSION, WM_DISPLAYCHANGE = 0x10, 0x16, 0x7E


class SI(ctypes.Structure):
    _fields_ = [("cb", w.DWORD), ("r", w.LPWSTR), ("desk", w.LPWSTR), ("title", w.LPWSTR)] + \
               [(f"d{i}", w.DWORD) for i in range(8)] + \
               [("sw", w.WORD), ("cb2", w.WORD), ("r2", ctypes.c_void_p)] + [(f"h{i}", w.HANDLE) for i in range(3)]


class PI(ctypes.Structure):
    _fields_ = [("proc", w.HANDLE), ("thread", w.HANDLE), ("pid", w.DWORD), ("tid", w.DWORD)]


class PMC(ctypes.Structure):
    _fields_ = [("cb", w.DWORD), ("faults", w.DWORD)] + [(n, ctypes.c_size_t) for n in
                ("peakWs", "ws", "a", "b", "c", "d", "pagefile", "peakPage", "private")]


class Game:
    running = []

    def __init__(self, desk):
        si, self.p = SI(cb=ctypes.sizeof(SI), desk="WinSta0\\dmtest"), PI()
        if not k.CreateProcessW(str(EXE), None, None, None, False, 0, None, None, ctypes.byref(si), ctypes.byref(self.p)):
            raise ctypes.WinError(ctypes.get_last_error())
        Game.running.append(self)
        self.hwnd = None
        for _ in range(50):
            time.sleep(0.2)
            found = []

            def each(h, _):
                pid, title = w.DWORD(), ctypes.create_unicode_buffer(64)
                u.GetWindowThreadProcessId(h, ctypes.byref(pid))
                u.GetWindowTextW(h, title, 64)
                if pid.value == self.p.pid and title.value == "Desk Moss" and u.IsWindowVisible(h):
                    found.append(h)
                return True
            u.EnumDesktopWindows(desk, ENUM(each), 0)
            if found:
                self.hwnd = found[0]
                break

    def rect(self):
        r = w.RECT()
        u.GetWindowRect(self.hwnd, ctypes.byref(r))
        return r.left, r.top, r.right - r.left, r.bottom - r.top

    def send(self, msg, wp=0):
        return u.SendMessageTimeoutW(self.hwnd, msg, wp, 0, 2, 5000, None)

    def alive(self):
        return k.WaitForSingleObject(self.p.proc, 0) != 0

    def close(self):
        u.PostMessageW(self.hwnd, WM_CLOSE, 0, 0)
        return k.WaitForSingleObject(self.p.proc, 8000) == 0

    def kill(self):
        k.TerminateProcess(self.p.proc, 1)
        k.WaitForSingleObject(self.p.proc, 5000)

    def cpu(self):
        t = [w.FILETIME() for _ in range(4)]
        k.GetProcessTimes(self.p.proc, *(ctypes.byref(x) for x in t))
        return sum((x.dwHighDateTime << 32 | x.dwLowDateTime) for x in t[2:]) / 1e7

    def private_mb(self):
        m = PMC(cb=ctypes.sizeof(PMC))
        ps.GetProcessMemoryInfo(self.p.proc, ctypes.byref(m), m.cb)
        return m.private / 2**20


def run(measure, out):
    desk = u.CreateDesktopW("dmtest", None, None, 0, 0x10000000, None)
    u.SetThreadDesktop(desk)

    def check(name, ok, extra=""):
        out.append(bool(ok))
        print(("통과  " if ok else "실패  ") + name, extra, flush=True)

    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        os.environ["APPDATA"] = tmp
        d = pathlib.Path(tmp) / "DeskMoss"
        save, cfg = d / "save.json", d / "settings.local.json"

        def load():
            return json.loads(save.read_text())

        g = Game(desk)
        check("창이 뜬다", g.hwnd)
        home = g.rect()
        g.send(WM_ENDSESSION, 1)
        check("Windows 종료 신호를 받으면 바로 저장", save.exists() and g.alive())
        check("창 닫기로 정상 종료", g.close())

        s = load()
        s.update(dew=4321, totalDew=12000, boughtExpand=8)
        save.write_text(json.dumps(s))
        c = json.loads(cfg.read_text()) if cfg.exists() else {}
        c.update(scale=3, stripX=-300)
        cfg.write_text(json.dumps(c))
        g = Game(desk)
        x = g.rect()[0]
        check("옮겨 둔 띠 위치로 켜진다", x == home[0] - 300, f"{home[0]} → {x}")
        u.SetWindowPos(g.hwnd, None, 5, 5, 0, 0, 0x1 | 0x4 | 0x10)
        moved = g.rect()
        g.send(WM_DISPLAYCHANGE)
        time.sleep(3)
        check("화면 구성이 바뀌면 옮겨 둔 자리로 돌아온다", moved[0] == 5 and g.rect()[:2] == (x, home[1]), g.rect())
        g.send(WM_ENDSESSION, 1)
        s = load()
        check("진행이 이어진다", s["dew"] >= 4321 and s["boughtExpand"] == 8, f"이슬 {s['dew']}")
        # 비트 0~3: 첫 이슬 · 1천 · 1만 · 정원 절반
        check("업적이 판정되고 저장된다", s["achDone"] & 0b1111 == 0b1111, bin(s["achDone"]))
        g.kill()
        g = Game(desk)
        g.send(WM_ENDSESSION, 1)
        check("강제 종료 뒤에도 진행이 남는다", load()["dew"] >= 4321)
        g.kill()
        save.write_text('{"dew": 43')
        g = Game(desk)
        g.send(WM_ENDSESSION, 1)
        check("세이브가 깨져도 .bak 으로 복구된다", load()["dew"] >= 4321 and list(d.glob("save.corrupt-*")),
              [p.name for p in d.iterdir()])
        if measure:
            time.sleep(5)
            c0, t0 = g.cpu(), time.time()
            time.sleep(measure)
            pct = (g.cpu() - c0) / (time.time() - t0) / os.cpu_count() * 100
            check("CPU 0.5% 이하", pct <= 0.5, f"{pct:.3f}% ({measure}초, {os.cpu_count()}스레드)")
            check("메모리 80MB 이하", g.private_mb() <= 80, f"Private {g.private_mb():.1f}MB")
        g.close()


def guarded(measure, out):
    try:
        run(measure, out)
    except Exception:  # 스레드 안의 오류도 실패로 센다
        traceback.print_exc()
        out.append(False)
    finally:  # 남은 게임이 단일 실행 잠금을 쥐고 있지 않게
        for g in Game.running:
            g.kill()


if __name__ == "__main__":
    a = argparse.ArgumentParser()
    a.add_argument("--measure", type=int, default=0)
    n = a.parse_args().measure
    res = []
    t = threading.Thread(target=guarded, args=(n, res))  # SetThreadDesktop 은 창이 없는 새 스레드에서만 된다
    t.start()
    t.join()
    print(f"{sum(res)}/{len(res)} 통과")
    sys.exit(0 if res and all(res) else 1)
