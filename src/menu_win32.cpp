// 우클릭 메뉴 (Win32 네이티브, 선행조사 함정 4). 글자는 OS 표시 언어를 따른다: 한국어면 한국어, 아니면 영어.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cwchar>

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
void FormatVersionLabel(wchar_t* out, size_t cap) {
    wchar_t ver[32] = {}, sha[32] = {};
    MultiByteToWideChar(CP_UTF8, 0, DM_VERSION, -1, ver, 32);
    MultiByteToWideChar(CP_UTF8, 0, DM_GIT_SHA, -1, sha, 32);
    std::swprintf(out, cap, L"Desk Moss v%ls (%ls)", ver, sha);
}
// 꾸미기 하위 메뉴: 잠긴 항목은 회색 + 조건
void AppendKitItem(HMENU m, bool ko, int id, const wchar_t* name, bool unlocked, long long need, bool checked) {
    wchar_t label[64];
    if (unlocked) std::swprintf(label, 64, L"%ls", name);
    else std::swprintf(label, 64, ko ? L"%ls — 이슬 %lld 모으면" : L"%ls — collect %lld dew", name, need);
    AppendMenuW(m, MF_STRING | (unlocked ? 0 : MF_GRAYED) | (checked ? MF_CHECKED : 0), id, label);
}

HMENU BuildKitMenu(const DmMenuState& st, bool ko) {
    static const wchar_t* const kThemes[2][kThemeCount] = {{L"Green (default)", L"Autumn leaves", L"Cherry blossom", L"Winter snow"},
                                                         {L"초록 (기본)", L"가을 단풍", L"벚꽃", L"겨울 눈"}};
    static const wchar_t* const kAccs[2][kAccCount] = {{L"Scarf", L"Bow tie", L"Flower garland", L"Bell", L"Star badge", L"Little bag"},
                                                     {L"목도리", L"나비넥타이", L"꽃목걸이", L"방울", L"별 배지", L"작은 가방"}};
    HMENU kit = CreatePopupMenu(), theme = CreatePopupMenu(), acc = CreatePopupMenu();
    for (int t = 0; t < kThemeCount; ++t)
        AppendKitItem(theme, ko, DM_MENU_THEME_0 + t, kThemes[ko][t], kit_theme_unlocked(t, st.totalDew), kThemeUnlock[t], st.theme == t);
    AppendKitItem(acc, ko, DM_MENU_ACC_NONE, ko ? L"없음" : L"None", true, 0, st.accessory == kAccNone);
    for (int a = 0; a < kAccCount; ++a)
        AppendKitItem(acc, ko, DM_MENU_ACC_0 + a, kAccs[ko][a], kit_acc_unlocked(a, st.totalDew), kAccUnlock[a], st.accessory == a);
    AppendKitItem(acc, ko, DM_MENU_ACC_0 + kAccMixed, ko ? L"골고루 (모스링마다 다르게)" : L"Mixed (one each)", kit_acc_unlocked(0, st.totalDew), kAccUnlock[0],
                  st.accessory == kAccMixed);
    AppendMenuW(kit, MF_POPUP, reinterpret_cast<UINT_PTR>(theme), ko ? L"색 테마" : L"Color theme");
    AppendMenuW(kit, MF_POPUP, reinterpret_cast<UINT_PTR>(acc), ko ? L"모스링 꾸미기" : L"Mossling outfit");
    return kit; // 상위 메뉴를 DestroyMenu 하면 하위도 함께 지워진다
}
// 도감: 등급별 하위 메뉴, 보유는 '이름 ★★', 없는 것은 회색, 히든은 발견 전 '??? — 힌트'. 고르는 동작은 없다
HMENU BuildDexMenu(const unsigned char* stars, bool ko) {
    static const wchar_t* const kTier[2][4] = {{L"Common", L"Rare", L"Legendary", L"Hidden"}, {L"일반", L"희귀", L"전설", L"히든"}};
    static const int kFirst[5] = {0, gacha::kFirstRare, gacha::kFirstLegend, gacha::kFirstHidden, gacha::kSpecies};
    HMENU dex = CreatePopupMenu();
    AppendMenuW(dex, MF_STRING | MF_GRAYED, 0,
                ko ? L"확률: 일반 80% · 희귀 16% · 전설 4%" : L"Odds: Common 80% · Rare 16% · Legendary 4%");
    AppendMenuW(dex, MF_STRING | MF_GRAYED, 0,
                ko ? L"일반이 4번 연속이면 다음은 희귀 이상 · 히든은 조건으로"
                   : L"After 4 commons in a row, the next is Rare or better · Hidden ones need a condition");
    AppendMenuW(dex, MF_STRING | MF_GRAYED, 0,
                ko ? L"가진 모스링을 고르고 정원의 모스링을 누르면 그 자리로 데려옵니다"
                   : L"Pick one you own, then click a mossling in the garden to swap it in");
    AppendMenuW(dex, MF_SEPARATOR, 0, nullptr);
    for (int t = 0; t < 4; ++t) {
        HMENU sub = CreatePopupMenu();
        int owned = 0;
        for (int sp = kFirst[t]; sp < kFirst[t + 1]; ++sp) {
            wchar_t name[48] = {}, label[96];
            MultiByteToWideChar(CP_UTF8, 0, gacha::name(sp, ko), -1, name, 48);
            const int st = stars[sp];
            owned += st > 0;
            if (st > 0) std::swprintf(label, 96, L"%ls  %ls", name, st >= 3 ? L"★★★" : (st == 2 ? L"★★" : L"★"));
            else if (t == 3) {
                wchar_t hint[64] = {};
                MultiByteToWideChar(CP_UTF8, 0, gacha::hidden_hint(sp - gacha::kFirstHidden, ko), -1, hint, 64);
                std::swprintf(label, 96, L"??? — %ls", hint);
            } else std::swprintf(label, 96, L"%ls", name);
            AppendMenuW(sub, MF_STRING | (st > 0 ? 0 : MF_GRAYED), st > 0 ? DM_MENU_DEX_0 + sp : 0, label);
        }
        wchar_t title[32];
        std::swprintf(title, 32, L"%ls (%d/%d)", kTier[ko][t], owned, kFirst[t + 1] - kFirst[t]);
        AppendMenuW(dex, MF_POPUP, reinterpret_cast<UINT_PTR>(sub), title);
    }
    return dex;
}
} // namespace

DmMenuCmd dm_show_context_menu(void* h, const DmMenuState& st) {
    HWND hwnd = static_cast<HWND>(h);
    HMENU menu = CreatePopupMenu();
    if (!menu) return DM_MENU_NONE;
    const bool ko = dm_os_is_korean();

    wchar_t verLabel[96];
    FormatVersionLabel(verLabel, 96);
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, verLabel);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    AppendMenuW(menu, MF_STRING, DM_MENU_SCALE_2, ko ? L"배율 2배" : L"Size 2x");
    AppendMenuW(menu, MF_STRING, DM_MENU_SCALE_3, ko ? L"배율 3배" : L"Size 3x");
    AppendMenuW(menu, MF_STRING, DM_MENU_SCALE_4, ko ? L"배율 4배" : L"Size 4x");
    const int scaleId = st.scale <= 2 ? DM_MENU_SCALE_2 : (st.scale == 3 ? DM_MENU_SCALE_3 : DM_MENU_SCALE_4);
    CheckMenuRadioItem(menu, DM_MENU_SCALE_2, DM_MENU_SCALE_4, scaleId, MF_BYCOMMAND);

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(BuildKitMenu(st, ko)), ko ? L"꾸미기" : L"Customize");
    if (st.stars) AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(BuildDexMenu(st.stars, ko)), ko ? L"도감" : L"Collection");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, DM_MENU_TOPMOST, ko ? L"항상 위" : L"Always on top");
    CheckMenuItem(menu, DM_MENU_TOPMOST, MF_BYCOMMAND | (st.topmost ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(menu, MF_STRING, DM_MENU_SOUND, ko ? L"소리" : L"Sound");
    CheckMenuItem(menu, DM_MENU_SOUND, MF_BYCOMMAND | (st.sound ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(menu, MF_STRING, DM_MENU_STARTUP, ko ? L"Windows 시작 시 실행" : L"Start with Windows");
    CheckMenuItem(menu, DM_MENU_STARTUP, MF_BYCOMMAND | (st.startup ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, DM_MENU_QUIT, ko ? L"종료" : L"Quit");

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
