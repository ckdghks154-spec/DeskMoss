#pragma once
// 쓰다듬기 판정: 모스링 위에서 좌우로 두 번 꺾으면 한 번. 순수 로직 (그리기·입력 없음).

struct Petting {
    int farX = 0;      // 지금 방향에서 가장 멀리 간 커서 x
    int lastX = 0;
    int dir = 0;
    int turns = 0;     // 지금 획에서 방향이 바뀐 횟수
    double movedAt = -1e9;
    double readyAt = -1e9;
};

constexpr int kPetStroke = 4;        // px, 내부 좌표 — 이만큼 움직여야 한 획
constexpr int kPetTurns = 2;
constexpr double kPetGap = 0.6;      // s — 이보다 오래 멈추면 새 획
constexpr double kPetCooldown = 1.0; // s

// 매 프레임 호출. 이번 프레임에 쓰다듬어졌으면 true
bool pet_update(Petting& p, bool over, int x, double now);
