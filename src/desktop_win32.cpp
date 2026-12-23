// 바탕화면 보기·앞으로 불러오기 단축키·알림 영역 아이콘 (2026-12-24, 사용자 요청: "바탕화면 보기를 누르면 같이 내려간다").
// 1) 바탕화면 보기(Win+D·작업표시줄 끝)로 최소화되면 곧바로 되살리고, 바탕화면이 앞으로 오면 띠를 그 위로 다시 올린다.
// 2) 전역 단축키로 언제든 앞으로 불러온다. 다른 프로그램과 겹치지 않게 잘 안 쓰는 Ctrl+Alt+Shift 조합을 차례로 시도한다.
// 3) 작업표시줄 단추가 없는 창이라 잃어버리면 찾을 길이 없다 → 알림 영역 아이콘(왼쪽 클릭 불러오기, 오른쪽 클릭 메뉴).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include <cwchar>
#include <utility>

#include "win32_hooks.h"
#include "window_win32.h"

namespace {
constexpr int kHotkeyId = 0x4D4F; // 'MO'
constexpr UINT kTrayMsg = WM_APP + 0x4D;
struct Combo { UINT mods, vk; const wchar_t* label; };
// 잘 안 쓰는 세 키 조합부터. 이미 다른 프로그램이 잡고 있으면(RegisterHotKey 실패) 다음 것으로
constexpr Combo kCombos[] = {
    {MOD_CONTROL | MOD_ALT | MOD_SHIFT, 'M', L"Ctrl+Alt+Shift+M"},
    {MOD_CONTROL | MOD_ALT | MOD_SHIFT, VK_F12, L"Ctrl+Alt+Shift+F12"},
    {MOD_CONTROL | MOD_ALT | MOD_SHIFT, 'J', L"Ctrl+Alt+Shift+J"},
    {MOD_WIN | MOD_ALT | MOD_SHIFT, 'M', L"Win+Alt+Shift+M"},
};
const wchar_t* gHotkey = nullptr;
bool gSummon = false, gTrayMenu = false, gTray = false;
bool gWasDesktop = false;

bool add_tray(HWND hwnd) {
    NOTIFYICONDATAW n = {};
    n.cbSize = sizeof(n);
    n.hWnd = hwnd;
    n.uID = 1;
    n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    n.uCallbackMessage = kTrayMsg;
    n.hIcon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), L"GLFW_ICON", IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                            GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
    if (!n.hIcon) n.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512)) /* IDI_APPLICATION */;
    std::swprintf(n.szTip, 128, dm_os_is_korean() ? L"Desk Moss — 왼쪽 클릭: 불러오기 · 오른쪽 클릭: 메뉴%ls%ls"
                                                    : L"Desk Moss — left click: bring back · right click: menu%ls%ls",
                  gHotkey ? L" · " : L"", gHotkey ? gHotkey : L"");
    return Shell_NotifyIconW(NIM_ADD, &n) != FALSE;
}

bool is_desktop(HWND w) {
    if (!w) return false;
    if (w == GetShellWindow()) return true;
    wchar_t cls[32] = {};
    GetClassNameW(w, cls, 32);
    return std::wcscmp(cls, L"WorkerW") == 0 || std::wcscmp(cls, L"Progman") == 0;
}
} // namespace

const wchar_t* dm_desktop_start(void* h) {
    const HWND hwnd = static_cast<HWND>(h);
    for (const Combo& c : kCombos)
        if (RegisterHotKey(hwnd, kHotkeyId, c.mods | MOD_NOREPEAT, c.vk)) { gHotkey = c.label; break; }
    gTray = add_tray(hwnd);
    return gHotkey;
}

void dm_desktop_stop(void* h) {
    const HWND hwnd = static_cast<HWND>(h);
    if (gHotkey) UnregisterHotKey(hwnd, kHotkeyId);
    NOTIFYICONDATAW n = {};
    n.cbSize = sizeof(n);
    n.hWnd = hwnd;
    n.uID = 1;
    if (gTray) Shell_NotifyIconW(NIM_DELETE, &n);
    gTray = false;
}

const wchar_t* dm_hotkey_label() { return gHotkey; }
bool dm_take_summon() { return std::exchange(gSummon, false); }
bool dm_take_tray_menu() { return std::exchange(gTrayMenu, false); }

void dm_bring_front(void* h, bool topmost) {
    const HWND hwnd = static_cast<HWND>(h);
    if (IsIconic(hwnd) || !IsWindowVisible(hwnd)) ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    // 항상 위를 꺼 뒀어도 불렀을 때는 맨 위로 — 그 뒤로는 다른 창이 덮을 수 있게 둔다
    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    if (!topmost) SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

bool dm_keep_on_desktop(void* h, bool topmost) {
    const HWND hwnd = static_cast<HWND>(h);
    const bool desk = is_desktop(GetForegroundWindow());
    const bool lost = IsIconic(hwnd) != FALSE;
    const bool raise = lost || (desk && !gWasDesktop); // 바탕화면이 막 앞으로 왔을 때 한 번만 (계속 밀어 올리지 않는다)
    gWasDesktop = desk;
    if (raise) dm_bring_front(hwnd, topmost);
    return raise;
}

bool dm_desktop_msg(void* h, unsigned msg, unsigned long long wp, long long lp, long long* result) {
    const HWND hwnd = static_cast<HWND>(h);
    static const UINT kTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    if (msg == WM_HOTKEY && wp == kHotkeyId) { gSummon = true; *result = 0; return true; }
    if (msg == kTrayMsg) {
        const UINT ev = LOWORD(lp);
        if (ev == WM_LBUTTONUP || ev == WM_LBUTTONDBLCLK) gSummon = true;
        if (ev == WM_RBUTTONUP || ev == WM_CONTEXTMENU) { gSummon = true; gTrayMenu = true; }
        *result = 0;
        return true;
    }
    if (msg == kTaskbarCreated && gTray) gTray = add_tray(hwnd); // 탐색기가 다시 켜지면 아이콘도 다시
    // 바탕화면 보기가 최소화하면 곧바로 되살린다 (띠는 바탕화면 친구라 같이 내려가지 않는다)
    if (msg == WM_SIZE && wp == SIZE_MINIMIZED) PostMessageW(hwnd, WM_APP + 0x4E, 0, 0);
    if (msg == WM_APP + 0x4E) { ShowWindow(hwnd, SW_SHOWNOACTIVATE); *result = 0; return true; }
    return false;
}
