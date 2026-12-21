#pragma once
// Win32 전용 기능. 이 헤더는 windows.h 도 raylib.h 도 include 하지 않는다 (기획안 3장 R3).
// 창 핸들은 void* 로 주고받는다.

struct DmRect { int x, y, w, h; };

// 작업표시줄 바로 위 위치를 계산한다. 자동 숨김이면 화면 맨 아래에서 4px 위.
// 작업표시줄이 옆·위에 있으면 작업 영역 하단. 가로는 오른쪽 끝에서 16px.
DmRect dm_strip_rect(int width, int height);

// 작업표시줄·Alt+Tab 에서 숨기고, 클릭해도 포커스를 뺏지 않게 만든다.
void dm_make_tool_window(void* hwnd);

// 창을 화면 좌표(물리 픽셀)로 옮긴다. 포커스는 건드리지 않는다.
void dm_move_window(void* hwnd, DmRect r);

// 커서 위치를 창 안 좌표로. 창 밖이면 false. 클릭 통과 중에도 동작한다.
bool dm_cursor_in_window(void* hwnd, int* x, int* y);

// 마지막 키보드·마우스 입력 후 지난 초 (모스링 잠들기 판정, 기획안 5.4)
double dm_idle_seconds();

// 확인용: 지금 확장 스타일에 클릭 통과(WS_EX_TRANSPARENT)가 켜져 있나
bool dm_is_click_through(void* hwnd);
