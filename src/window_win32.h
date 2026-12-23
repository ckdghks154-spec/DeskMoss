#pragma once
#include "kit.h"
// Win32 전용 기능. 이 헤더는 windows.h 도 raylib.h 도 include 하지 않는다 (기획안 3장 R3).
// 창 핸들은 void* 로 주고받는다.

#include <functional>

struct DmRect { int x, y, w, h; };

// 작업표시줄 바로 위 위치를 계산한다. 자동 숨김이면 화면 맨 아래에서 4px 위.
// 작업표시줄이 옆·위에 있으면 작업 영역 하단. 가로는 오른쪽 끝에서 16px.
// offsetX 를 주면 그만큼 가로로 옮기고(드래그 손잡이, 기획안 4장 R4), 화면 밖으로 나가지 않게 자른다.
// 화면 끝 가까이(kStripSnap)면 왼쪽·오른쪽 끝에 착 붙이고, 잘린 offset 을 되돌려 준다.
DmRect dm_strip_rect(int width, int height, int* offsetX = nullptr);

// 지금 offset 에서 띠가 화면 왼쪽/오른쪽 끝에 붙었나 (StripAttach: strip_drag.h)
int dm_strip_attach(int width, int height, int offsetX);

// 커서의 화면 x (창 밖이어도 동작 — 드래그 중 커서가 띠를 벗어날 때). 못 읽으면 false (잠금 화면 등)
bool dm_cursor_screen_x(int* x);

// 작업표시줄·Alt+Tab 에서 숨기고, 클릭해도 포커스를 뺏지 않게 만든다.
void dm_make_tool_window(void* hwnd);

// 창을 화면 좌표(물리 픽셀)로 옮긴다. 포커스는 건드리지 않는다.
void dm_move_window(void* hwnd, DmRect r, bool topmost = true);

// 항상 위 켜기·끄기 (우클릭 메뉴, 기획안 4장)
void dm_set_topmost(void* hwnd, bool on);

// 우클릭 메뉴. 48px 띠 창 안에 그리면 항목이 잘리므로 Win32 네이티브 메뉴를 쓴다 (선행조사 함정 4)
enum DmMenuCmd : int {
    DM_MENU_NONE = 0,
    DM_MENU_SCALE_2 = 1001,
    DM_MENU_SCALE_3 = 1002,
    DM_MENU_SCALE_4 = 1003,
    DM_MENU_TOPMOST = 1010,
    DM_MENU_SOUND = 1011,
    DM_MENU_STARTUP = 1012,
    DM_MENU_MOVE = 1013,   // 위치 조정 모드: 띠를 좌우로 끌어 옮기고 '조정 종료' 버튼(좌클릭)으로 끝낸다
    DM_MENU_QUIT = 1020,
    DM_MENU_THEME_0 = 1100,  // 꾸미기 키트 색 테마 1100~1107 (kit.h)
    DM_MENU_ACC_NONE = 1200, // 액세서리 없음, 1201~1210 = 0~9, 1211 = 골고루
    DM_MENU_ACC_0 = 1201,
    DM_MENU_DEX_0 = 2000,    // 도감에서 고른 종류 2000+종류 → 정원 모스링을 클릭해 데려오기
};

struct DmMenuState {
    int scale = 3;       // 2·3·4
    bool topmost = true;
    bool sound = false;
    bool startup = false;
    Kit kit;                 // 꾸미기 키트 (kit.h): 지금 고른 것 + 가진 것
    long long stardust = 0;  // 도감 머리말: 별가루 보유
    int bonusPct = 0;        //   모든 이슬 보너스 % (별의 축복 + 도감 보너스)
    const unsigned char* stars = nullptr; // 도감: 종류별 별 (gacha::kSpecies 개), 없으면 도감 생략
};

// (menu_win32.cpp) 커서 자리에 메뉴를 띄우고 고른 명령을 돌려준다. 취소하면 DM_MENU_NONE
DmMenuCmd dm_show_context_menu(void* hwnd, const DmMenuState& state);

// Windows 시작 시 실행 — HKCU\Software\Microsoft\Windows\CurrentVersion\Run (기획안 4장)
bool dm_is_run_at_startup();
bool dm_set_run_at_startup(bool on);

// OS 표시 언어가 한국어인지 (툴팁 언어 선택, 기획안 6장)
bool dm_os_is_korean();

// 바탕화면 보기·앞으로 불러오기·알림 영역 (desktop_win32.cpp). start: 단축키를 잡고 아이콘을 단다 — 잡은 단축키 이름(없으면 nullptr)
const wchar_t* dm_desktop_start(void* hwnd);
void dm_desktop_stop(void* hwnd);
const wchar_t* dm_hotkey_label();          // 우클릭 메뉴 안내용
bool dm_take_summon();                     // 단축키나 알림 영역 아이콘으로 불렀다 (한 번 읽으면 지워짐)
bool dm_take_tray_menu();                  // 알림 영역 아이콘을 오른쪽 클릭했다 → 메뉴를 연다
void dm_bring_front(void* hwnd, bool topmost);
bool dm_keep_on_desktop(void* hwnd, bool topmost); // 1초마다: 최소화됐거나 바탕화면이 막 앞으로 왔으면 다시 올린다

// exe 안에 넣어 둔 픽셀 한글 글꼴(갈무리9, res/DeskMoss.rc.in 의 DM_FONT). 없으면 false (테스트 exe 등)
bool dm_pixel_font(const unsigned char** data, int* size);

// 저장이 안 되고 있다고 알리는 경고 창. wait 면 닫을 때까지 멈추고, 아니면 창만 띄우고 게임은 계속 돈다
void dm_warn_save(bool ko, bool wait);

// 커서 위치를 창 안 좌표로. 창 밖이면 false. 클릭 통과 중에도 동작한다.
bool dm_cursor_in_window(void* hwnd, int* x, int* y);

// 마지막 키보드·마우스 입력 후 지난 초 (모스링 잠들기 판정, 기획안 5.4)
double dm_idle_seconds();

// 확인용: 지금 확장 스타일에 클릭 통과(WS_EX_TRANSPARENT)가 켜져 있나
bool dm_is_click_through(void* hwnd);

// 다른 앱이 같은 모니터를 전체화면으로 덮고 있나
bool dm_fullscreen_over(void* hwnd);

// 해상도·모니터·작업표시줄이 바뀌었나. 물어보면 신호가 지워진다
bool dm_take_layout_changed();

// Windows 종료·로그오프 직전에 부를 함수 (저장용). 빈 함수를 주면 해제
void dm_on_session_end(std::function<void()> save);

// 창을 포커스를 뺏지 않고 보이거나 숨긴다
void dm_show_window(void* hwnd, bool show);

// 세션이 잠겼거나 연결이 끊겼나
bool dm_session_locked();

// 지정한 시간만큼 잔다 (쉬는 동안 CPU 를 식힌다)
void dm_sleep_ms(int ms);
