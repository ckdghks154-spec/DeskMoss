#pragma once
// 띠 창의 자리와 쉬기: 전체화면 앱이 덮으면 숨고, 화면 구성이 바뀌면 자리를 다시 잡는다 (기획안 2·4장).
// Win32 호출은 window_win32 가 맡는다. main.cpp 가 매 프레임 strip_window_update 를 부른다.
#include "strip_drag.h"

struct StripWindow {
    bool hidden = false;    // 전체화면 앱 때문에 숨긴 상태
    int fullscreenHits = 0; // 창 전환 순간의 오탐을 피하려고 2번 연속일 때만 숨긴다
    int relayout = 0;       // 남은 자리 다시 잡기 횟수
    double nextCheck = 0;
    double forceUntil = 0;  // 불러온 뒤 이 시각까지는 전체화면 앱이 있어도 숨지 않는다
    bool summoned = false;  // 방금 불렀다 — main 이 모스링 하트로 반긴다 (읽고 지운다)
};

// 1초마다 살핀다. savedX 는 사용자가 정한 가로 위치(잘리기 전 값) — 작은 화면에 잠깐 붙였다 돌아와도 제자리로 온다.
// 반환: 지금 쉬어야 하나 (숨었거나 화면이 잠김)
bool strip_window_update(StripWindow& s, void* hwnd, double now, int w, int h, StripDrag& drag, int savedX, bool topmost);
