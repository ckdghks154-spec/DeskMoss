#pragma once
// Win32 파일끼리만 쓰는 내부 연결 (windows.h 없이 선언만). 띠 창 서브클래스(window_win32.cpp NoActivateProc)가
// 받은 메시지를 메뉴 그리기(menu_win32.cpp)와 바탕화면·단축키·알림 영역(desktop_win32.cpp)에 넘긴다.
// 처리했으면 true 와 결과값(*result)을 돌려준다.
bool dm_menu_owner_msg(unsigned msg, long long lp, long long* result);
bool dm_desktop_msg(void* hwnd, unsigned msg, unsigned long long wp, long long lp, long long* result);
