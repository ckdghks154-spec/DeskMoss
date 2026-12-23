// 띠 드래그 손잡이 판정·이동 거리 검사 (기획안 4장 R4).
#include <cstdio>

#include "../src/strip_drag.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

int main() {
    // 손잡이는 정원 왼쪽 끝부터 4px (경계 포함·제외)
    CHECK(!strip_drag_handle_at(255, 256));
    CHECK(strip_drag_handle_at(256, 256));
    CHECK(strip_drag_handle_at(259, 256));
    CHECK(!strip_drag_handle_at(260, 256));

    // 평소에는 불투명한 손잡이만 잡힌다 (투명 픽셀이나 손잡이 밖은 안 잡힘)
    CHECK(!strip_drag_grab_at(false, false, true, 256, 256));
    CHECK(!strip_drag_grab_at(false, true, false, 256, 256));
    CHECK(!strip_drag_grab_at(false, true, true, 255, 256));
    CHECK(strip_drag_grab_at(false, true, true, 256, 256));

    // 위치 조정 모드에서는 띠 창 안이면 투명한 부분·손잡이 밖도 다 잡힌다 (창 밖은 안 잡힘)
    CHECK(!strip_drag_grab_at(true, false, false, 256, 256));
    CHECK(strip_drag_grab_at(true, true, false, 256, 256));
    CHECK(strip_drag_grab_at(true, true, false, 10, 256));
    CHECK(strip_drag_grab_at(true, true, true, 319, 256));

    // 잡기 전에는 움직여도 offset 이 그대로
    StripDrag d;
    strip_drag_update(d, 500);
    CHECK(d.offset == 0);

    // 왼쪽으로 120px 끌면 -120, 놓은 뒤 다시 잡아 오른쪽 30px → -90 (이전 위치에서 이어진다)
    strip_drag_begin(d, 1000);
    strip_drag_update(d, 880);
    CHECK(d.offset == -120);
    strip_drag_end(d);
    CHECK(!d.active);
    strip_drag_update(d, 2000);
    CHECK(d.offset == -120);
    strip_drag_begin(d, 400);
    strip_drag_update(d, 430);
    CHECK(d.offset == -90);

    // 화면 끝에서 잘린 값(dm_strip_rect 가 되돌려 준 값)에서 다시 시작해도 튀지 않는다
    d.offset = -50; // 잘렸다고 가정
    strip_drag_begin(d, 700);
    strip_drag_update(d, 710);
    CHECK(d.offset == -40);

    std::printf("strip_drag: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
