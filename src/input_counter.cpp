// Win32 번역 단위. raylib.h 를 include 하지 않으므로 NOUSER 를 정의하지 않는다 (기획안 3장 R3).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>

#include <cstdio>

#include "input_counter.h"

namespace {
int gCount = 0;

// RAWINPUT 하나를 보고 1번으로 칠지 정한다. 키 코드·버튼 종류는 저장하지 않는다
void CountRaw(LPARAM lp) {
    RAWINPUT ri;
    UINT size = sizeof(ri);
    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lp), RID_INPUT, &ri, &size, sizeof(RAWINPUTHEADER)) ==
        static_cast<UINT>(-1))
        return;
    if (ri.header.dwType == RIM_TYPEKEYBOARD) {
        if (ri.data.keyboard.Flags & RI_KEY_BREAK) ++gCount; // 꾹 누름 자동 반복은 세지 않는다
    } else if (ri.header.dwType == RIM_TYPEMOUSE) {
        USHORT f = ri.data.mouse.usButtonFlags;
        if (f & RI_MOUSE_LEFT_BUTTON_DOWN) ++gCount;
        if (f & RI_MOUSE_RIGHT_BUTTON_DOWN) ++gCount;
        if (f & RI_MOUSE_MIDDLE_BUTTON_DOWN) ++gCount;
    }
}

bool Register(HWND hwnd) {
    RAWINPUTDEVICE rid[2] = {};
    rid[0].usUsagePage = 0x01; rid[0].usUsage = 0x06; // 키보드
    rid[0].dwFlags = RIDEV_INPUTSINK; rid[0].hwndTarget = hwnd;
    rid[1].usUsagePage = 0x01; rid[1].usUsage = 0x02; // 마우스
    rid[1].dwFlags = RIDEV_INPUTSINK; rid[1].hwndTarget = hwnd;
    return RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE)) == TRUE;
}

LRESULT CALLBACK InputProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_INPUT) CountRaw(lp);
    return DefSubclassProc(hwnd, msg, wp, lp); // WM_INPUT 은 기본 처리로 정리해야 한다
}

LRESULT CALLBACK SelftestProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INPUT) CountRaw(lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}
} // namespace

bool dm_input_start(void* h) {
    HWND hwnd = static_cast<HWND>(h);
    if (!SetWindowSubclass(hwnd, InputProc, 2, 0)) return false;
    return Register(hwnd);
}

int dm_input_take() {
    int n = gCount;
    gCount = 0;
    return n;
}

int dm_input_selftest(int seconds) {
    WNDCLASSW wc = {};
    wc.lpfnWndProc = SelftestProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"DeskMossCountTest";
    RegisterClassW(&wc);
    // 메시지 전용 창 — 화면에 아무것도 뜨지 않는다
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, wc.hInstance, nullptr);
    // GUI 프로그램이라 콘솔이 없다 → %TEMP%\deskmoss-count.txt 에 쓴다 (횟수만)
    wchar_t path[MAX_PATH];
    GetTempPathW(MAX_PATH, path);
    lstrcatW(path, L"deskmoss-count.txt");
    FILE* out = nullptr;
    if (_wfopen_s(&out, path, L"w") != 0 || !out) return 2;
    if (!hwnd || !Register(hwnd)) {
        std::fprintf(out, "Raw Input 등록 실패\n");
        std::fclose(out);
        return 1;
    }
    DWORD start = GetTickCount(), lastReport = start;
    int total = 0;
    std::fprintf(out, "입력 횟수만 셉니다 (%d초). 어떤 키인지는 보지 않습니다.\n", seconds);
    std::fflush(out);
    while (GetTickCount() - start < static_cast<DWORD>(seconds) * 1000) {
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 200, QS_ALLINPUT);
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        if (GetTickCount() - lastReport >= 5000) {
            total += dm_input_take();
            lastReport = GetTickCount();
            std::fprintf(out, "%3lu초: 누적 %d번\n", (lastReport - start) / 1000, total);
            std::fflush(out);
        }
    }
    total += dm_input_take();
    std::fprintf(out, "끝: 총 %d번\n", total);
    std::fclose(out);
    DestroyWindow(hwnd);
    return 0;
}
