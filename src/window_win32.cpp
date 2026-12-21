// Win32 번역 단위. raylib.h 를 include 하지 않으므로 NOUSER/NOGDI 를 정의하지 않는다 (기획안 3장 R3).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>

#include "window_win32.h"

DmRect dm_strip_rect(int width, int height) {
    APPBARDATA abd = {};
    abd.cbSize = sizeof(abd);
    bool autoHide = (SHAppBarMessage(ABM_GETSTATE, &abd) & ABS_AUTOHIDE) != 0;

    HMONITOR mon = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(mon, &mi);

    int bottom = mi.rcWork.bottom;
    if (autoHide) {
        bottom = mi.rcMonitor.bottom - 4;
    } else if (SHAppBarMessage(ABM_GETTASKBARPOS, &abd)) {
        bool atBottom = abd.uEdge == ABE_BOTTOM;
        if (atBottom) bottom = abd.rc.top;
    }
    DmRect r;
    r.w = width;
    r.h = height;
    r.x = mi.rcWork.right - 16 - width;
    r.y = bottom - height;
    return r;
}

static LRESULT CALLBACK NoActivateProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    // 클릭해도 활성화하지 않는다 → 쓰던 창의 포커스·한글 조합이 유지됨 (선행조사 2-5)
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefSubclassProc(hwnd, msg, wp, lp);
}

void dm_make_tool_window(void* h) {
    HWND hwnd = static_cast<HWND>(h);
    ShowWindow(hwnd, SW_HIDE);
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    ex &= ~static_cast<LONG_PTR>(WS_EX_APPWINDOW);
    ex |= WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST;
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
    SetWindowSubclass(hwnd, NoActivateProc, 1, 0);
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

void dm_move_window(void* h, DmRect r) {
    SetWindowPos(static_cast<HWND>(h), HWND_TOPMOST, r.x, r.y, r.w, r.h, SWP_NOACTIVATE);
}

bool dm_cursor_in_window(void* h, int* x, int* y) {
    POINT p;
    if (!GetCursorPos(&p)) return false;
    RECT rc;
    GetWindowRect(static_cast<HWND>(h), &rc);
    if (p.x < rc.left || p.x >= rc.right || p.y < rc.top || p.y >= rc.bottom) return false;
    *x = p.x - rc.left;
    *y = p.y - rc.top;
    return true;
}

double dm_idle_seconds() {
    LASTINPUTINFO li = {};
    li.cbSize = sizeof(li);
    if (!GetLastInputInfo(&li)) return 0;
    return (GetTickCount() - li.dwTime) / 1000.0;
}

bool dm_is_click_through(void* h) {
    return (GetWindowLongPtrW(static_cast<HWND>(h), GWL_EXSTYLE) & WS_EX_TRANSPARENT) != 0;
}
