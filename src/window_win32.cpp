// Win32 번역 단위. raylib.h 를 include 하지 않으므로 NOUSER/NOGDI 를 정의하지 않는다 (기획안 3장 R3).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include <winreg.h>

#include <cwchar>

#include "window_win32.h"

#ifndef DM_VERSION
#define DM_VERSION "0.0.0"
#endif
#ifndef DM_GIT_SHA
#define DM_GIT_SHA "dev"
#endif

namespace {
constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunValue[] = L"DeskMoss";

void FormatVersionLabel(wchar_t* out, size_t cap) {
    wchar_t ver[32] = {}, sha[32] = {};
    MultiByteToWideChar(CP_UTF8, 0, DM_VERSION, -1, ver, 32);
    MultiByteToWideChar(CP_UTF8, 0, DM_GIT_SHA, -1, sha, 32);
    std::swprintf(out, cap, L"Desk Moss v%ls (%ls)", ver, sha);
}
} // namespace

DmRect dm_strip_rect(int width, int height, int* offsetX) {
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
    if (offsetX) {
        const int minOff = mi.rcWork.left - r.x, maxOff = mi.rcWork.right - width - r.x;
        if (*offsetX < minOff) *offsetX = minOff;
        if (*offsetX > maxOff) *offsetX = maxOff;
        r.x += *offsetX;
    }
    return r;
}

bool dm_cursor_screen_x(int* x) {
    POINT p;
    if (!GetCursorPos(&p)) return false;
    *x = p.x;
    return true;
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

void dm_move_window(void* h, DmRect r, bool topmost) {
    SetWindowPos(static_cast<HWND>(h), topmost ? HWND_TOPMOST : HWND_NOTOPMOST, r.x, r.y, r.w, r.h, SWP_NOACTIVATE);
}

void dm_set_topmost(void* h, bool on) {
    SetWindowPos(static_cast<HWND>(h), on ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

DmMenuCmd dm_show_context_menu(void* h, const DmMenuState& st) {
    HWND hwnd = static_cast<HWND>(h);
    HMENU menu = CreatePopupMenu();
    if (!menu) return DM_MENU_NONE;

    wchar_t verLabel[96];
    FormatVersionLabel(verLabel, 96);
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, verLabel);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    AppendMenuW(menu, MF_STRING, DM_MENU_SCALE_2, L"배율 2배");
    AppendMenuW(menu, MF_STRING, DM_MENU_SCALE_3, L"배율 3배");
    AppendMenuW(menu, MF_STRING, DM_MENU_SCALE_4, L"배율 4배");
    const int scaleId = st.scale <= 2 ? DM_MENU_SCALE_2 : (st.scale == 3 ? DM_MENU_SCALE_3 : DM_MENU_SCALE_4);
    CheckMenuRadioItem(menu, DM_MENU_SCALE_2, DM_MENU_SCALE_4, scaleId, MF_BYCOMMAND);

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, DM_MENU_TOPMOST, L"항상 위");
    CheckMenuItem(menu, DM_MENU_TOPMOST, MF_BYCOMMAND | (st.topmost ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(menu, MF_STRING, DM_MENU_SOUND, L"소리");
    CheckMenuItem(menu, DM_MENU_SOUND, MF_BYCOMMAND | (st.sound ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(menu, MF_STRING, DM_MENU_STARTUP, L"Windows 시작 시 실행");
    CheckMenuItem(menu, DM_MENU_STARTUP, MF_BYCOMMAND | (st.startup ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, DM_MENU_QUIT, L"종료");

    POINT p;
    GetCursorPos(&p);
    // NOACTIVATE 창은 SetForegroundWindow 가 실패하면 바깥 클릭으로 메뉴가 안 닫힌다.
    // 메뉴를 여는 동안만 NOACTIVATE 를 빼고, 닫으면 원래대로 돌린다
    const HWND prev = GetForegroundWindow();
    const LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex & ~static_cast<LONG_PTR>(WS_EX_NOACTIVATE));
    SetForegroundWindow(hwnd);
    const int cmd = TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, p.x, p.y, hwnd, nullptr);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
    if (prev && prev != hwnd && IsWindow(prev)) SetForegroundWindow(prev); // 쓰던 창 포커스 복구
    DestroyMenu(menu);
    return static_cast<DmMenuCmd>(cmd);
}

bool dm_os_is_korean() {
    const LANGID lang = GetUserDefaultUILanguage();
    return PRIMARYLANGID(lang) == LANG_KOREAN;
}

bool dm_is_run_at_startup() {
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) return false;
    wchar_t buf[1024];
    DWORD size = sizeof(buf), type = 0;
    const LONG r = RegQueryValueExW(key, kRunValue, nullptr, &type, reinterpret_cast<LPBYTE>(buf), &size);
    RegCloseKey(key);
    return r == ERROR_SUCCESS && type == REG_SZ;
}

bool dm_set_run_at_startup(bool on) {
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRunKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) !=
        ERROR_SUCCESS)
        return false;
    bool ok = false;
    if (on) {
        wchar_t path[MAX_PATH];
        const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
        if (n > 0 && n < MAX_PATH) {
            wchar_t quoted[MAX_PATH + 4];
            quoted[0] = L'"';
            lstrcpynW(quoted + 1, path, MAX_PATH);
            const size_t len = std::wcslen(quoted);
            quoted[len] = L'"';
            quoted[len + 1] = L'\0';
            ok = RegSetValueExW(key, kRunValue, 0, REG_SZ, reinterpret_cast<const BYTE*>(quoted),
                                static_cast<DWORD>((len + 2) * sizeof(wchar_t))) == ERROR_SUCCESS;
        }
    } else {
        const LONG r = RegDeleteValueW(key, kRunValue);
        ok = (r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND);
    }
    RegCloseKey(key);
    return ok;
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
