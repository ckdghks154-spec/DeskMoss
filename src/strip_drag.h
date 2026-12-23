#pragma once
// 띠 가로 위치 옮기기 (기획안 4장 R4): 정원 왼쪽 끝 4px 손잡이를 잡고 좌우로 끈다.
// 순수 계산만 한다. 화면 밖으로 나가지 않게 자르는 건 dm_strip_rect(…, &offset) 가 맡는다.
// tests/test_strip_drag.cpp 가 검사한다.

constexpr int kStripHandleW = 4; // 손잡이 폭 (320×48 캔버스 픽셀)
constexpr int kStripMargin = 16; // 기본 위치: 오른쪽 끝에서 16px 띄움 (화면 픽셀)
constexpr int kStripSnap = 12;   // 화면 끝에 이만큼 가까우면 착 붙는다 (화면 픽셀)

// 위치 조정 모드의 '조정 종료' 버튼 (320×48 캔버스 좌표). 좌클릭으로만 끝낸다.
constexpr int kMoveDoneX = 260, kMoveDoneY = 3, kMoveDoneW = 56, kMoveDoneH = 16;

// 화면 가장자리 붙임 상태. 왼쪽 끝에 붙으면 좌우 반전처럼 그려서 왼쪽 화면 끝에 딱 붙여 보인다.
enum StripAttach : int { STRIP_ATTACH_NONE = 0, STRIP_ATTACH_LEFT = 1, STRIP_ATTACH_RIGHT = 2 };

struct StripDrag {
    bool active = false;
    int offset = 0;       // 기본 위치(오른쪽 끝)에서 가로로 옮긴 거리, 화면 픽셀. 왼쪽이 음수
    int startCursorX = 0; // 잡은 순간의 커서 화면 x
    int startOffset = 0;
};

// 띠 창 왼쪽 끝 x 를 화면 작업 영역 안으로 자르고, 가장자리 가까이면 착 붙인다
inline int strip_place_x(int wantX, int workLeft, int workRight, int width) {
    const int maxX = workRight - width;
    if (maxX <= workLeft) return workLeft;
    if (wantX <= workLeft + kStripSnap) return workLeft;
    if (wantX >= maxX - kStripSnap) return maxX;
    if (wantX < workLeft) return workLeft;
    if (wantX > maxX) return maxX;
    return wantX;
}

// 창 왼쪽 x 로 화면 가장자리 붙임 상태를 고른다
inline int strip_attach_at(int windowX, int workLeft, int workRight, int width) {
    if (windowX <= workLeft) return STRIP_ATTACH_LEFT;
    if (windowX + width >= workRight) return STRIP_ATTACH_RIGHT;
    return STRIP_ATTACH_NONE;
}

// 캔버스 x 가 정원 왼쪽 끝 손잡이 안인가
inline bool strip_drag_handle_at(int canvasX, int gardenX0) {
    return canvasX >= gardenX0 && canvasX < gardenX0 + kStripHandleW;
}

// 띠를 잡을 수 있는 자리인가. 평소에는 불투명한 정원 왼쪽 끝 4px 손잡이만,
// 위치 조정 모드(moveMode)에서는 띠 창 안이면 어디든 잡아서 가로로 끌 수 있다.
inline bool strip_drag_grab_at(bool moveMode, bool inside, bool opaque, int canvasX, int gardenX0) {
    if (!inside) return false;
    return moveMode || (opaque && strip_drag_handle_at(canvasX, gardenX0));
}

// 위치 조정 모드 '조정 종료' 버튼 위인가 (캔버스 좌표, 반전과 무관하게 화면 그대로)
inline bool strip_move_done_at(int canvasX, int canvasY) {
    return canvasX >= kMoveDoneX && canvasX < kMoveDoneX + kMoveDoneW && canvasY >= kMoveDoneY &&
           canvasY < kMoveDoneY + kMoveDoneH;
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
