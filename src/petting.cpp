#include "petting.h"

#include <cstdlib>

bool pet_update(Petting& p, bool over, int x, double now) {
    // 몸 밖이면 아무것도 바꾸지 않는다 — 가장자리를 살짝 벗어나도 획이 이어진다
    if (!over) return false;

    // 오래 멈췄으면 새 획을 센다 (쿨다운은 유지)
    const bool moved = x != p.lastX;
    if (now - p.movedAt > kPetGap) {
        p.dir = 0;
        p.turns = 0;
        p.farX = x;
    }
    p.lastX = x;
    if (moved) p.movedAt = now;

    // 가장 멀리 간 곳에서 반대쪽으로 kPetStroke 넘게 돌아서면 한 번 꺾은 것
    const int d = x - p.farX;
    if (p.dir == 0) {
        if (std::abs(d) >= kPetStroke) {
            p.dir = d > 0 ? 1 : -1;
            p.farX = x;
        }
    } else if (d * p.dir > 0) {
        p.farX = x;
    } else if (std::abs(d) >= kPetStroke) {
        p.dir = -p.dir;
        p.farX = x;
        ++p.turns;
    }

    // 쿨다운 동안 쌓인 획이 멈춘 커서에서 터지지 않게 움직인 프레임에만 준다
    if (moved && p.turns >= kPetTurns && now >= p.readyAt) {
        p.turns = 0;
        p.readyAt = now + kPetCooldown;
        return true;
    }
    return false;
}
