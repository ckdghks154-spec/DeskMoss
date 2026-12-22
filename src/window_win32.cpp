// Win32 번역 단위. raylib.h 를 include 하지 않으므로 NOUSER/NOGDI 를 정의하지 않는다 (기획안 3장 R3).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include <winreg.h>

#include <cwchar>
#include <thread>

#include "gacha.h"
#include "kit.h"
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
// 꾸미기 하위 메뉴: 잠긴 항목은 회색 + 조건
void AppendKitItem(HMENU m, int id, const wchar_t* name, bool unlocked, long long need, bool checked) {
    wchar_t label[64];
    if (unlocked) std::swprintf(label, 64, L"%ls", name);
    else std::swprintf(label, 64, L"%ls — 이슬 %lld 모으면", name, need);
    AppendMenuW(m, MF_STRING | (unlocked ? 0 : MF_GRAYED) | (checked ? MF_CHECKED : 0), id, label);
}

HMENU BuildKitMenu(const DmMenuState& st) {
    static const wchar_t* const kThemes[kThemeCount] = {L"초록 (기본)", L"가을 단풍", L"벚꽃", L"겨울 눈"};
    static const wchar_t* const kAccs[kAccCount] = {L"목도리", L"나비넥타이", L"꽃목걸이", L"방울", L"별 배지", L"작은 가방"};
    HMENU kit = CreatePopupMenu(), theme = CreatePopupMenu(), acc = CreatePopupMenu();
    for (int t = 0; t < kThemeCount; ++t)
        AppendKitItem(theme, DM_MENU_THEME_0 + t, kThemes[t], kit_theme_unlocked(t, st.totalDew), kThemeUnlock[t], st.theme == t);
    AppendKitItem(acc, DM_MENU_ACC_NONE, L"없음", true, 0, st.accessory == kAccNone);
    for (int a = 0; a < kAccCount; ++a)
        AppendKitItem(acc, DM_MENU_ACC_0 + a, kAccs[a], kit_acc_unlocked(a, st.totalDew), kAccUnlock[a], st.accessory == a);
    AppendKitItem(acc, DM_MENU_ACC_0 + kAccMixed, L"골고루 (모스링마다 다르게)", kit_acc_unlocked(0, st.totalDew), kAccUnlock[0],
                  st.accessory == kAccMixed);
    AppendMenuW(kit, MF_POPUP, reinterpret_cast<UINT_PTR>(theme), L"색 테마");
    AppendMenuW(kit, MF_POPUP, reinterpret_cast<UINT_PTR>(acc), L"모스링 꾸미기");
    return kit; // 상위 메뉴를 DestroyMenu 하면 하위도 함께 지워진다
}
// 도감: 등급별 하위 메뉴, 보유는 '이름 ★★', 없는 것은 회색, 히든은 발견 전 '??? — 힌트'. 고르는 동작은 없다
HMENU BuildDexMenu(const unsigned char* stars) {
    static const wchar_t* const kTier[4] = {L"일반", L"희귀", L"전설", L"히든"};
    static const int kFirst[5] = {0, gacha::kFirstRare, gacha::kFirstLegend, gacha::kFirstHidden, gacha::kSpecies};
    HMENU dex = CreatePopupMenu();
    AppendMenuW(dex, MF_STRING | MF_GRAYED, 0, L"확률: 일반 80% · 희귀 16% · 전설 4%");
    AppendMenuW(dex, MF_STRING | MF_GRAYED, 0, L"일반이 4번 연속이면 다음은 희귀 이상 · 히든은 조건으로");
    AppendMenuW(dex, MF_STRING | MF_GRAYED, 0, L"가진 모스링을 고르고 정원의 모스링을 누르면 그 자리로 데려옵니다");
    AppendMenuW(dex, MF_SEPARATOR, 0, nullptr);
    for (int t = 0; t < 4; ++t) {
        HMENU sub = CreatePopupMenu();
        int owned = 0;
        for (int sp = kFirst[t]; sp < kFirst[t + 1]; ++sp) {
            wchar_t name[48] = {}, label[96];
            MultiByteToWideChar(CP_UTF8, 0, gacha::name(sp, true), -1, name, 48);
            const int st = stars[sp];
            owned += st > 0;
            if (st > 0) std::swprintf(label, 96, L"%ls  %ls", name, st >= 3 ? L"★★★" : (st == 2 ? L"★★" : L"★"));
            else if (t == 3) {
                wchar_t hint[64] = {};
                MultiByteToWideChar(CP_UTF8, 0, gacha::hidden_hint(sp - gacha::kFirstHidden, true), -1, hint, 64);
                std::swprintf(label, 96, L"??? — %ls", hint);
            } else std::swprintf(label, 96, L"%ls", name);
            AppendMenuW(sub, MF_STRING | (st > 0 ? 0 : MF_GRAYED), st > 0 ? DM_MENU_DEX_0 + sp : 0, label);
        }
        wchar_t title[32];
        std::swprintf(title, 32, L"%ls (%d/%d)", kTier[t], owned, kFirst[t + 1] - kFirst[t]);
        AppendMenuW(dex, MF_POPUP, reinterpret_cast<UINT_PTR>(sub), title);
    }
    return dex;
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
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(BuildKitMenu(st)), L"꾸미기");
    if (st.stars) AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(BuildDexMenu(st.stars)), L"도감");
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
