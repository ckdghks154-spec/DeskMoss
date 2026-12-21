#pragma once
// 입력 횟수 집계 (기획안 2장·5.2 R4). Raw Input + RIDEV_INPUTSINK.
// **어떤 키·버튼인지는 읽자마자 버리고 횟수만 센다.** 전역 훅은 쓰지 않는다.
// 키보드: 키를 뗄 때(RI_KEY_BREAK) 1번 / 마우스: 왼·오른·가운데 버튼 누를 때 1번. 이동·휠 제외.
// 관리자 권한 창이 앞에 있으면 Windows(UIPI)가 막아서 세지 못한다 — 우회하지 않는다 (선행조사 2-6).

// 창에 Raw Input 을 연결한다. 실패하면 false
bool dm_input_start(void* hwnd);

// 지난 호출 이후 들어온 입력 횟수를 꺼낸다
int dm_input_take();

// 확인용: 화면 없이 seconds 초 동안 세고 5초마다 횟수만 출력한다 (--count-test)
int dm_input_selftest(int seconds);
