#pragma once
// 띠 가로 위치 옮기기 (기획안 4장 R4): 정원 왼쪽 끝 4px 손잡이를 잡고 좌우로 끈다.
// 순수 계산만 한다. 화면 밖으로 나가지 않게 자르는 건 dm_strip_rect(…, &offset) 가 맡는다.
// tests/test_strip_drag.cpp 가 검사한다.

constexpr int kStripHandleW = 4; // 손잡이 폭 (320×48 캔버스 픽셀)

struct StripDrag {
    bool active = false;
    int offset = 0;       // 기본 위치(오른쪽 끝)에서 가로로 옮긴 거리, 화면 픽셀. 왼쪽이 음수
    int startCursorX = 0; // 잡은 순간의 커서 화면 x
    int startOffset = 0;
};

// 캔버스 x 가 정원 왼쪽 끝 손잡이 안인가
inline bool strip_drag_handle_at(int canvasX, int gardenX0) {
    return canvasX >= gardenX0 && canvasX < gardenX0 + kStripHandleW;
}

inline void strip_drag_begin(StripDrag& d, int cursorScreenX) {
    d.active = true;
    d.startCursorX = cursorScreenX;
    d.startOffset = d.offset;
}

// 끄는 중 커서 위치로 원하는 offset 을 정한다 (자르기 전 값)
inline void strip_drag_update(StripDrag& d, int cursorScreenX) {
    if (d.active) d.offset = d.startOffset + (cursorScreenX - d.startCursorX);
}

inline void strip_drag_end(StripDrag& d) { d.active = false; }
