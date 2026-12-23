// 우클릭 메뉴 (Win32 네이티브, 선행조사 함정 4). 글자는 OS 표시 언어를 따른다: 한국어면 한국어, 아니면 영어.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cwchar>
#include <string>
#include <vector>

#include "gacha.h"
#include "kit.h"
#include "win32_hooks.h"
#include "window_win32.h"

#ifndef DM_VERSION
#define DM_VERSION "0.0.0"
#endif
#ifndef DM_GIT_SHA
#define DM_GIT_SHA "dev"
#endif

namespace {
// ── 픽셀 글꼴 메뉴 (2026-12-24): Windows 메뉴는 글꼴을 못 바꾸므로 항목을 owner-draw 로 바꿔 직접 그린다.
// 글꼴은 상점과 같은 갈무리9(exe 리소스), 색은 상점 판과 같은 어두운 초록. 10px 격자의 정수배라 또렷하다.
constexpr COLORREF kBg = RGB(0x18, 0x23, 0x1f), kSel = RGB(0x3a, 0x6a, 0x48), kText = RGB(0xff, 0xfd, 0xf2),
                   kDim = RGB(0x6f, 0x9a, 0x78), kCheck = RGB(0x9c, 0xf0, 0x7a), kLine = RGB(0x3b, 0x57, 0x47);
struct Item { std::wstring text; bool sep, popup; };
std::vector<Item> gItems; // 열려 있는 메뉴의 항목 (dwItemData = 번호 + 1)
HFONT gFont = nullptr;
int gPx = 0;
HBRUSH gBgBrush = nullptr;

HFONT MenuFont(HWND hwnd) {
    static bool added = false;
    if (!added) { // exe 안 글꼴을 이 프로세스에만 등록
        added = true;
        const unsigned char* d = nullptr;
        int n = 0;
        DWORD cnt = 0;
        if (dm_pixel_font(&d, &n)) AddFontMemResourceEx(const_cast<unsigned char*>(d), static_cast<DWORD>(n), nullptr, &cnt);
    }
    const UINT dpi = GetDpiForWindow(hwnd);
    const int px = 10 * (dpi >= 96 ? static_cast<int>(dpi * 2 / 96) : 2); // 100% 20px · 150% 30px · 200% 40px
    if (gFont && px == gPx) return gFont;
    if (gFont) DeleteObject(gFont);
    gPx = px;
    for (const wchar_t* face : {L"Galmuri9 Regular", L"Galmuri9", L"Malgun Gothic"}) {
        gFont = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                            NONANTIALIASED_QUALITY, DEFAULT_PITCH, face);
        HDC dc = GetDC(nullptr);
        HGDIOBJ old = SelectObject(dc, gFont);
        wchar_t got[64] = {};
        GetTextFaceW(dc, 64, got);
        SelectObject(dc, old);
        ReleaseDC(nullptr, dc);
        if (std::wcsncmp(got, L"Galmuri", 7) == 0 || std::wcscmp(face, L"Malgun Gothic") == 0) break;
        DeleteObject(gFont);
    }
    return gFont;
}

void MakeOwnerDraw(HMENU m) {
    if (!gBgBrush) gBgBrush = CreateSolidBrush(kBg);
    MENUINFO mi = {};
    mi.cbSize = sizeof(mi);
    mi.fMask = MIM_BACKGROUND;
    mi.hbrBack = gBgBrush;
    SetMenuInfo(m, &mi);
    for (int i = 0, n = GetMenuItemCount(m); i < n; ++i) {
        wchar_t buf[160] = {};
        MENUITEMINFOW it = {};
        it.cbSize = sizeof(it);
        it.fMask = MIIM_FTYPE | MIIM_STRING | MIIM_SUBMENU;
        it.dwTypeData = buf;
        it.cch = 160;
        if (!GetMenuItemInfoW(m, static_cast<UINT>(i), TRUE, &it)) continue;
        gItems.push_back(Item{buf, (it.fType & MFT_SEPARATOR) != 0, it.hSubMenu != nullptr});
        MENUITEMINFOW set = {};
        set.cbSize = sizeof(set);
        set.fMask = MIIM_FTYPE | MIIM_DATA;
        set.fType = it.fType | MFT_OWNERDRAW;
        set.dwItemData = gItems.size();
        SetMenuItemInfoW(m, static_cast<UINT>(i), TRUE, &set);
        if (it.hSubMenu) MakeOwnerDraw(it.hSubMenu);
    }
}

// 체크 표시 (상점 체크와 같은 모양) — 한 칸 = px/10
void DrawCheck(HDC dc, int x, int y, int u) {
    static const char* const kRows[] = {"....g", "...gg", "g.gg.", "ggg..", ".g..."};
    HBRUSH b = CreateSolidBrush(kCheck);
    for (int r = 0; r < 5; ++r)
        for (int c = 0; c < 5; ++c)
            if (kRows[r][c] == 'g') { RECT q{x + c * u, y + r * u, x + (c + 1) * u, y + (r + 1) * u}; FillRect(dc, &q, b); }
    DeleteObject(b);
}

void FormatVersionLabel(wchar_t* out, size_t cap) {
    wchar_t ver[32] = {}, sha[32] = {};
    MultiByteToWideChar(CP_UTF8, 0, DM_VERSION, -1, ver, 32);
    MultiByteToWideChar(CP_UTF8, 0, DM_GIT_SHA, -1, sha, 32);
    std::swprintf(out, cap, L"Desk Moss v%ls (%ls)", ver, sha);
}
// 꾸미기 하위 메뉴: 안 가진 항목은 회색 + 상점 가격 (사는 곳은 상점 '테마'·'액세서리' 탭)
void AppendKitItem(HMENU m, bool ko, int id, const wchar_t* name, bool owned, long long price, bool checked) {
    wchar_t label[80];
    if (owned) std::swprintf(label, 80, L"%ls", name);
    else std::swprintf(label, 80, ko ? L"%ls — 상점에서 이슬 %lld" : L"%ls — %lld dew in the shop", name, price);
    AppendMenuW(m, MF_STRING | (owned ? 0 : MF_GRAYED) | (checked ? MF_CHECKED : 0), id, label);
}

HMENU BuildKitMenu(const DmMenuState& st, bool ko) {
    static const wchar_t* const kThemes[2][kThemeCount] = {
        {L"Green (default)", L"Autumn leaves", L"Cherry blossom", L"Winter snow", L"Summer sea", L"Sunset", L"Lavender", L"Golden moss"},
        {L"초록 (기본)", L"가을 단풍", L"벚꽃", L"겨울 눈", L"여름 바다", L"노을", L"라벤더", L"황금 이끼"}};
    static const wchar_t* const kAccs[2][kAccCount] = {
        {L"Scarf", L"Bow tie", L"Flower garland", L"Bell", L"Star badge", L"Little bag", L"Leaf cape", L"Pearl necklace",
         L"Striped scarf", L"Heart badge"},
        {L"목도리", L"나비넥타이", L"꽃목걸이", L"방울", L"별 배지", L"작은 가방", L"잎 망토", L"진주 목걸이", L"줄무늬 목도리",
         L"하트 배지"}};
    HMENU kit = CreatePopupMenu(), theme = CreatePopupMenu(), acc = CreatePopupMenu();
    const Kit& k = st.kit;
    for (int t = 0; t < kThemeCount; ++t)
        AppendKitItem(theme, ko, DM_MENU_THEME_0 + t, kThemes[ko][t], kit_theme_owned(k, t), kThemePrice[t], k.theme == t);
    AppendKitItem(acc, ko, DM_MENU_ACC_NONE, ko ? L"없음" : L"None", true, 0, k.accessory == kAccNone);
    for (int a = 0; a < kAccCount; ++a)
        AppendKitItem(acc, ko, DM_MENU_ACC_0 + a, kAccs[ko][a], kit_acc_owned(k, a), kAccPrice[a], k.accessory == a);
    const bool any = kit_acc_owned_count(k) > 0;
    AppendMenuW(acc, MF_STRING | (any ? 0 : MF_GRAYED) | (k.accessory == kAccMixed ? MF_CHECKED : 0), DM_MENU_ACC_0 + kAccMixed,
                ko ? L"골고루 (가진 것을 모스링마다 다르게)" : L"Mixed (one each of what you own)");
    AppendMenuW(kit, MF_POPUP, reinterpret_cast<UINT_PTR>(theme), ko ? L"색 테마" : L"Color theme");
    AppendMenuW(kit, MF_POPUP, reinterpret_cast<UINT_PTR>(acc), ko ? L"모스링 꾸미기" : L"Mossling outfit");
    return kit; // 상위 메뉴를 DestroyMenu 하면 하위도 함께 지워진다
}
// 도감: 등급별 하위 메뉴, 보유는 '이름 ★★', 없는 것은 회색, 히든은 발견 전 '??? — 힌트'. 고르는 동작은 없다
HMENU BuildDexMenu(const unsigned char* stars, bool ko, long long stardust, int bonusPct) {
    static const wchar_t* const kTier[2][4] = {{L"Common", L"Rare", L"Legendary", L"Hidden"}, {L"일반", L"희귀", L"전설", L"히든"}};
    static const int kFirst[5] = {0, gacha::kFirstRare, gacha::kFirstLegend, gacha::kFirstHidden, gacha::kSpecies};
    HMENU dex = CreatePopupMenu();
    wchar_t head[96];
    std::swprintf(head, 96, ko ? L"별가루 %lld · 모든 이슬 +%d%% (도감 · 별의 축복 · 정원의 희귀 이상)" : L"Stardust %lld · All dew +%d%% (collection · blessing · rare+ in garden)",
                  stardust, bonusPct);
    AppendMenuW(dex, MF_STRING | MF_GRAYED, 0, head);
    AppendMenuW(dex, MF_STRING | MF_GRAYED, 0,
                ko ? L"중복은 별가루로 · 만난 종류마다 +0.5%, ★3마다 +0.5% · 정원에 희귀 +1% 전설 +3% 히든 +5%"
                   : L"Duplicates give stardust · +0.5% per species, +0.5% per ★3 · In garden: Rare +1% Legend +3% Hidden +5%");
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

bool dm_menu_owner_msg(unsigned msg, long long lp, long long* result) {
    if (msg == WM_MEASUREITEM) {
        auto* m = reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
        if (m->CtlType != ODT_MENU || m->itemData == 0 || m->itemData > gItems.size() || gPx == 0) return false;
        const Item& it = gItems[m->itemData - 1];
        if (it.sep) { m->itemWidth = gPx; m->itemHeight = gPx / 2; }
        else {
            HDC dc = GetDC(nullptr);
            HGDIOBJ old = SelectObject(dc, gFont);
            SIZE sz = {};
            GetTextExtentPoint32W(dc, it.text.c_str(), static_cast<int>(it.text.size()), &sz);
            SelectObject(dc, old);
            ReleaseDC(nullptr, dc);
            m->itemWidth = static_cast<UINT>(sz.cx + gPx * 3 + gPx / 3); // 왼쪽 체크 칸 + 오른쪽 화살표 칸
            m->itemHeight = static_cast<UINT>(gPx + gPx / 2);
        }
        *result = TRUE;
        return true;
    }
    if (msg != WM_DRAWITEM) return false;
    auto* d = reinterpret_cast<DRAWITEMSTRUCT*>(lp);
    if (d->CtlType != ODT_MENU || d->itemData == 0 || d->itemData > gItems.size()) return false;
    const Item& it = gItems[d->itemData - 1];
    const RECT rc = d->rcItem;
    const bool sel = (d->itemState & ODS_SELECTED) && !(d->itemState & (ODS_GRAYED | ODS_DISABLED));
    HBRUSH bg = CreateSolidBrush(sel ? kSel : kBg);
    FillRect(d->hDC, &rc, bg);
    DeleteObject(bg);
    const int u = gPx / 10;
    if (it.sep) {
        RECT line{rc.left + u * 4, (rc.top + rc.bottom) / 2, rc.right - u * 4, (rc.top + rc.bottom) / 2 + u};
        HBRUSH b = CreateSolidBrush(kLine);
        FillRect(d->hDC, &line, b);
        DeleteObject(b);
    } else {
        if (d->itemState & ODS_CHECKED) DrawCheck(d->hDC, rc.left + u * 3, (rc.top + rc.bottom) / 2 - u * 3, u); // 3~8칸
        HGDIOBJ old = SelectObject(d->hDC, gFont);
        SetBkMode(d->hDC, TRANSPARENT);
        SetTextColor(d->hDC, (d->itemState & (ODS_GRAYED | ODS_DISABLED)) ? kDim : kText);
        RECT tr{rc.left + gPx + u * 3, rc.top, rc.right - gPx, rc.bottom}; // 체크와 3칸 띄움
        DrawTextW(d->hDC, it.text.c_str(), -1, &tr, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX);
        if (it.popup) { // 하위 메뉴 화살표: 픽셀 ▶ (Windows 기본 화살표는 어두운 판에 안 보여 가린다)
            const int ax = rc.right - gPx + u * 2, ay = (rc.top + rc.bottom) / 2;
            HBRUSH b = CreateSolidBrush(kDim);
            for (int k = 0; k < 4; ++k) { RECT q{ax + k * u, ay - (3 - k) * u, ax + (k + 1) * u, ay + (4 - k) * u}; FillRect(d->hDC, &q, b); }
            DeleteObject(b);
            ExcludeClipRect(d->hDC, rc.right - gPx, rc.top, rc.right, rc.bottom);
        }
        SelectObject(d->hDC, old);
    }
    *result = TRUE;
    return true;
}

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
    AppendMenuW(menu, MF_STRING, DM_MENU_MOVE, ko ? L"위치 조정" : L"Move strip");

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(BuildKitMenu(st, ko)), ko ? L"꾸미기" : L"Customize");
    if (st.stars) AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(BuildDexMenu(st.stars, ko, st.stardust, st.bonusPct)), ko ? L"도감" : L"Collection");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, DM_MENU_TOPMOST, ko ? L"항상 위" : L"Always on top");
    CheckMenuItem(menu, DM_MENU_TOPMOST, MF_BYCOMMAND | (st.topmost ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(menu, MF_STRING, DM_MENU_SOUND, ko ? L"소리" : L"Sound");
    CheckMenuItem(menu, DM_MENU_SOUND, MF_BYCOMMAND | (st.sound ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(menu, MF_STRING, DM_MENU_STARTUP, ko ? L"Windows 시작 시 실행" : L"Start with Windows");
    CheckMenuItem(menu, DM_MENU_STARTUP, MF_BYCOMMAND | (st.startup ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    wchar_t keyLabel[96]; // 앞으로 불러오기 안내 (desktop_win32.cpp) — 단축키를 못 잡았으면 알림 영역 아이콘만
    if (dm_hotkey_label()) std::swprintf(keyLabel, 96, ko ? L"불러오기: %ls · 알림 영역 아이콘" : L"Bring back: %ls · tray icon", dm_hotkey_label());
    else std::swprintf(keyLabel, 96, ko ? L"불러오기: 알림 영역 아이콘 클릭" : L"Bring back: click the tray icon");
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, keyLabel);
    AppendMenuW(menu, MF_STRING, DM_MENU_QUIT, ko ? L"종료" : L"Quit");

    gItems.clear();
    MenuFont(hwnd);
    MakeOwnerDraw(menu);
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
    gItems.clear();
    return static_cast<DmMenuCmd>(cmd);
}
