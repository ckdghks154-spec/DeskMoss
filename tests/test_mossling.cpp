// 모스링 시선 테스트. 외부 라이브러리 없음
#include <cstdio>

#include "../src/mossling.h"

namespace {
int gPass = 0, gFail = 0;

void check(bool ok, const char* expr, int line) {
    if (ok) ++gPass;
    else {
        ++gFail;
        std::printf("FAIL %d: %s\n", line, expr);
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

Mossling makeMoss(MState st, int dir) {
    Mossling m;
    m.x = 100; // 몸 가운데 = 110
    m.dir = dir;
    m.st = st;
    return m;
}

int lookOf(const Mossling& m, int gazeX) {
    int lift = 0;
    return mossling_look(m, 0, &lift, gazeX).look;
}

void TestNoCursor() {
    CHECK(lookOf(makeMoss(MState::Walk, 1), -1) == 1);
    CHECK(lookOf(makeMoss(MState::Rest, -1), -1) == 1);
}

void TestGazeDirections() {
    CHECK(lookOf(makeMoss(MState::Walk, 1), 130) == 1);  // 오른쪽, 정방향
    CHECK(lookOf(makeMoss(MState::Walk, 1), 90) == -1);  // 왼쪽, 정방향
    CHECK(lookOf(makeMoss(MState::Walk, -1), 130) == -1); // 오른쪽, 반전
    CHECK(lookOf(makeMoss(MState::Walk, -1), 90) == 1);   // 왼쪽, 반전
}

void TestDeadZone() {
    Mossling m = makeMoss(MState::Rest, 1);
    CHECK(lookOf(m, 114) == 0); // d = 4
    CHECK(lookOf(m, 106) == 0); // d = -4
    CHECK(lookOf(m, 115) != 0); // d = 5
    CHECK(lookOf(m, 105) != 0); // d = -5
}

void TestOtherStatesIgnoreCursor() {
    CHECK(lookOf(makeMoss(MState::Seek, 1), 90) == 1);
    CHECK(lookOf(makeMoss(MState::Pick, 1), 90) == 1);
    CHECK(lookOf(makeMoss(MState::Sleep, 1), 90) == 1);
}

void TestGazeZeroIsCursor() {
    CHECK(lookOf(makeMoss(MState::Walk, 1), 0) == -1);
}

void TestBlinkWhileGazing() {
    Mossling m = makeMoss(MState::Walk, 1);
    m.blinking = true;
    int lift = 0;
    art::MossLook o = mossling_look(m, 0, &lift, 90);
    CHECK(o.look == -1);
    CHECK(o.eyes == art::EYES_BLINK);
}
} // namespace

int main() {
    TestNoCursor();
    TestGazeDirections();
    TestDeadZone();
    TestOtherStatesIgnoreCursor();
    TestGazeZeroIsCursor();
    TestBlinkWhileGazing();
    std::printf("mossling: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
