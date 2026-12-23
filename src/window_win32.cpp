// Win32 번역 단위. raylib.h 를 include 하지 않으므로 NOUSER/NOGDI 를 정의하지 않는다 (기획안 3장 R3).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include <winreg.h>
#include <dwmapi.h>
#include <wtsapi32.h>

#include <cwchar>
#include <thread>
#include <utility>

#include "strip_drag.h"
#include "win32_hooks.h"
#include "window_win32.h"

namespace {
constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunValue[] = L"DeskMoss";
bool gLocked = false; // 세션 잠금·연결 끊김 동안은 로직만 천천히 돌린다
bool gLayoutChanged = false;          // 해상도·모니터·작업표시줄이 바뀌었다 → 띠 자리를 다시 잡는다
std::function<void()> gOnSessionEnd;  // Windows 종료·로그오프 직전에 부를 저장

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
    const int baseX = mi.rcWork.right - kStripMargin - width;
    const int wantX = baseX + (offsetX ? *offsetX : 0);
    const int x = strip_place_x(wantX, mi.rcWork.left, mi.rcWork.right, width);
    DmRect r;
    r.w = width;
    r.h = height;
    r.x = x;
    r.y = bottom - height;
    if (offsetX) *offsetX = x - baseX;
    return r;
}

int dm_strip_attach(int width, int height, int offsetX) {
    (void)height;
    HMONITOR mon = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(mon, &mi);
    const int baseX = mi.rcWork.right - kStripMargin - width;
    return strip_attach_at(baseX + offsetX, mi.rcWork.left, mi.rcWork.right, width);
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
    long long res = 0; // 메뉴 픽셀 글꼴 그리기 · 단축키 · 알림 영역 · 바탕화면 보기
    if ((msg == WM_MEASUREITEM || msg == WM_DRAWITEM) && dm_menu_owner_msg(msg, lp, &res)) return static_cast<LRESULT>(res);
    if (dm_desktop_msg(hwnd, msg, wp, lp, &res)) return static_cast<LRESULT>(res);
    static const UINT kTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated"); // 탐색기가 다시 켜졌다
    if (msg == WM_DISPLAYCHANGE || (msg == WM_SETTINGCHANGE && wp == SPI_SETWORKAREA) || msg == kTaskbarCreated)
        gLayoutChanged = true;
    // 이 메시지에서 돌아가면 곧 강제로 꺼진다 → 여기서 바로 저장
    if (msg == WM_ENDSESSION && wp && gOnSessionEnd) gOnSessionEnd();
    if (msg == WM_WTSSESSION_CHANGE) {
        // 잠금·연결 끊김은 시작, 풀림·재연결은 해제
        switch (wp) {
        case WTS_SESSION_LOCK:
        case WTS_CONSOLE_DISCONNECT:
        case WTS_REMOTE_DISCONNECT:
            gLocked = true;
            break;
        case WTS_SESSION_UNLOCK:
        case WTS_CONSOLE_CONNECT:
        case WTS_REMOTE_CONNECT:
            gLocked = false;
            break;
        default:
            break;
        }
    }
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
    WTSRegisterSessionNotification(hwnd, NOTIFY_FOR_THIS_SESSION);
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

bool dm_os_is_korean() {
    const LANGID lang = GetUserDefaultUILanguage();
    return PRIMARYLANGID(lang) == LANG_KOREAN;
}

void dm_warn_save(bool ko, bool wait) {
    // 따로 띄워야 자리를 비운 사이에도 이슬이 쌓이고 저장을 다시 시도한다. 주인 창이 없어 닫으면 쓰던 창으로 포커스가 돌아간다
    std::thread box([ko] {
        MessageBoxW(nullptr,
                    ko ? L"진행 상황을 저장하지 못하고 있어요.\n지금 끄면 새로 얻은 것이 사라질 수 있어요.\n\n"
                         L"디스크 공간을 확인하고, 다른 프로그램이 %APPDATA%\\DeskMoss 폴더를 쓰고 있다면 닫은 뒤 다시 켜 주세요.\n"
                         L"다른 PC 에서 더 새로운 버전으로 저장했다면 게임을 업데이트해 주세요."
                       : L"Your progress is not being saved.\nAnything new may be lost when you quit.\n\n"
                         L"Check your disk space, close any program using the %APPDATA%\\DeskMoss folder, then restart.\n"
                         L"If you saved with a newer version on another PC, please update the game.",
                    L"Desk Moss", MB_OK | MB_ICONWARNING | MB_TOPMOST);
    });
    if (wait) box.join();
    else box.detach();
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

bool dm_fullscreen_over(void* h) {
    const HWND hwnd = static_cast<HWND>(h);
    const HWND fg = GetForegroundWindow();
    if (!fg || fg == hwnd || !IsWindowVisible(fg)) return false;

    // 셸(작업표시줄·바탕화면·Alt+Tab 등)은 전체화면 앱이 아니다
    const HWND shell = GetShellWindow();
    if (shell) {
        DWORD fgPid = 0, shellPid = 0;
        GetWindowThreadProcessId(fg, &fgPid);
        GetWindowThreadProcessId(shell, &shellPid);
        if (fgPid == shellPid) return false;
    }

    // 시작 메뉴·검색·알림 센터도 덮는 앱이 아니다
    wchar_t cls[64] = {};
    if (GetClassNameW(fg, cls, 64) > 0 && std::wcscmp(cls, L"Windows.UI.Core.CoreWindow") == 0) return false;

    // 제목 표시줄이 있는 창은 전체화면이 아니다
    if ((GetWindowLongPtrW(fg, GWL_STYLE) & WS_CAPTION) == WS_CAPTION) return false;

    const HMONITOR monFg = MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST);
    if (monFg != MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST)) return false;

    RECT rc = {};
    if (FAILED(DwmGetWindowAttribute(fg, DWMWA_EXTENDED_FRAME_BOUNDS, &rc, sizeof(rc)))) {
        if (!GetWindowRect(fg, &rc)) return false;
    }
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(monFg, &mi)) return false;
    return rc.left <= mi.rcMonitor.left && rc.top <= mi.rcMonitor.top && rc.right >= mi.rcMonitor.right &&
           rc.bottom >= mi.rcMonitor.bottom;
}

bool dm_take_layout_changed() { return std::exchange(gLayoutChanged, false); }

void dm_on_session_end(std::function<void()> save) { gOnSessionEnd = std::move(save); }

void dm_show_window(void* h, bool show) {
    ShowWindow(static_cast<HWND>(h), show ? SW_SHOWNOACTIVATE : SW_HIDE);
}

bool dm_session_locked() {
    return gLocked;
}

void dm_sleep_ms(int ms) {
    Sleep(ms > 0 ? static_cast<DWORD>(ms) : 0);
}

bool dm_pixel_font(const unsigned char** data, int* size) {
    HRSRC r = FindResourceW(nullptr, L"DM_FONT", MAKEINTRESOURCEW(10)); // 10 = RT_RCDATA
    if (!r) return false;
    HGLOBAL g = LoadResource(nullptr, r);
    const DWORD n = SizeofResource(nullptr, r);
    const void* p = g ? LockResource(g) : nullptr;
    if (!p || n == 0) return false;
    *data = static_cast<const unsigned char*>(p);
    *size = static_cast<int>(n);
    return true;
}
