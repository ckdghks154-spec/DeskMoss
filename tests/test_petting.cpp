// 쓰다듬기 판정 테스트 (기획안 5.4). 외부 라이브러리 없음
#include <cstdio>

#include "../src/petting.h"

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

constexpr double kFrame = 1.0 / 60.0;

// 커서를 1px 씩 1/60초 프레임으로 옮기며 pet_update 를 부른다
struct Cursor {
    Petting p;
    double t = 0.0;
    int x = 0;
    int pets = 0;
    double lastPetAt = -1e9;
    bool tooSoon = false;

    Cursor(int startX, bool over = true) : x(startX) { feed(over); }

    bool feed(bool over) {
        const double now = t;
        const bool pet = pet_update(p, over, x, now);
        if (pet) {
            if (now - lastPetAt < kPetCooldown) tooSoon = true;
            lastPetAt = now;
            ++pets;
        }
        t += kFrame;
        return pet;
    }
    bool step(int dx, bool over = true) {
        x += dx;
        return feed(over);
    }
    void moveTo(int target, bool over = true) {
        const int dir = target > x ? 1 : -1;
        while (x != target) step(dir, over);
    }
    void hold(int frames, bool over = true) {
        for (int i = 0; i < frames; ++i) feed(over);
    }
};

void TestOneWay() {
    Cursor c(100);
    c.moveTo(114); // 14px 한 방향 통과
    CHECK(c.pets == 0);
}

void TestRightLeftOnly() {
    Cursor c(100);
    c.moveTo(114);
    c.moveTo(110); // 한 번만 꺾음
    CHECK(c.pets == 0);
}

void TestRightLeftRight() {
    Cursor c(100);
    c.moveTo(114);
    c.moveTo(110);
    c.moveTo(114);
    c.hold(120); // 한 번 준 뒤로는 더 안 나온다
    CHECK(c.pets == 1);
}

void TestJitter() {
    Cursor c(100);
    for (int i = 0; i < 45; ++i) { // 4프레임 × 45 = 3초
        c.moveTo(102);
        c.moveTo(100);
    }
    CHECK(c.pets == 0);
}

void TestPauseResets() {
    Cursor c(100);
    c.moveTo(114);
    c.moveTo(110); // 한 번 꺾음
    c.hold(60);    // 1초 정지 → 획 리셋
    c.moveTo(118);
    CHECK(c.pets == 0);
}

void TestContinuousRubbing() {
    Cursor c(100);
    int target = 110;
    for (int f = 0; f < 300; ++f) { // 5초
        if (c.x == target) target = target == 110 ? 100 : 110;
        c.step(target > c.x ? 1 : -1);
    }
    CHECK(c.pets >= 4);
    CHECK(c.pets <= 6);
    CHECK(!c.tooSoon);
}

void TestOvershoot() {
    Cursor c(110);
    c.moveTo(100); // 왼쪽
    c.moveTo(113); // 오른쪽 → 한 번 꺾임
    // 오른쪽 가장자리 밖으로 0.2초 나갔다가 다시 들어와 왼쪽으로
    c.step(1, false);
    c.hold(11, false);
    c.moveTo(100, true);
    c.hold(30);
    CHECK(c.pets == 1);
}

void TestNoPetWhenStill() {
    Cursor c(100);
    int target = 110;
    while (c.t < 1.3 || c.pets == 0) { // 첫 하트 뒤 쿨다운 안에서 계속 문지른다
        if (c.x == target) target = target == 110 ? 100 : 110;
        c.step(target > c.x ? 1 : -1);
    }
    CHECK(c.pets == 1);
    c.hold(60); // 멈춘 커서에서는 하트가 나오지 않는다
    CHECK(c.pets == 1);
}

void TestNotOver() {
    Cursor c(100, false);
    int target = 110;
    for (int f = 0; f < 300; ++f) {
        if (c.x == target) target = target == 110 ? 100 : 110;
        c.step(target > c.x ? 1 : -1, false);
    }
    CHECK(c.pets == 0);
}

void TestVerticalOnly() {
    Cursor c(100);
    c.hold(180); // x 고정 3초
    CHECK(c.pets == 0);
}
} // namespace

int main() {
    TestOneWay();
    TestRightLeftOnly();
    TestRightLeftRight();
    TestJitter();
    TestPauseResets();
    TestContinuousRubbing();
    TestOvershoot();
    TestNoPetWhenStill();
    TestNotOver();
    TestVerticalOnly();
    std::printf("petting: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
