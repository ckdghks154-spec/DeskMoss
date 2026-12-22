#pragma once
// 모스링 상태 기계 — 순수 로직 (raylib·Win32 없음). 8Hz 로직 틱마다 한 번 tick().
#include <cstdint>

#include "art.h"

enum class MState { Walk, Rest, Sleep, Seek, Pick };

struct Mossling {
    int x = 0;          // 칸 왼쪽 위치 (내부 좌표). 몸 가운데는 x + 10
    int dir = 1;        // 1 오른쪽, -1 왼쪽
    MState st = MState::Rest;
    int timer = 16;     // 현재 상태가 남은 틱
    int variant = 0;    // 생김새 0~11 (gacha::moss_variant 가 종류에서 정한다)
    int species = 0;    // 종류 (gacha.h) — 0 새싹
    double togetherSec = 0; // 깨어 함께한 시간 (growth.h)
    int badgeT = 0;     // NEW·★ 표시 남은 틱
    bool badgeNew = false;
    int badgeStars = 0;
    int blinkIn = 30;   // 다음 깜빡임까지 틱
    bool blinking = false;
    int zzPhase = 0;
    int targetX = -1;   // 줍으러 가는 이슬의 가운데 x (Seek)
    int pickT = 0;      // 줍기 연출 진행 틱 (Pick)
    bool picked = false; // 이번 틱에 이슬을 주웠다 → world 가 처리하고 끈다
};

struct Rng {
    uint32_t s;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    int range(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<uint32_t>(hi - lo + 1)); }
};

constexpr int kMossCenter = 10;

// minX~maxX: 칸 왼쪽이 움직일 수 있는 범위. sleepy: 입력이 5분 넘게 없음 (기획안 5.4)
void mossling_tick(Mossling& m, int minX, int maxX, bool sleepy, Rng& rng);

// 이슬을 줍으러 가게 한다. 걷기·쉬기 중일 때만 true
bool mossling_seek(Mossling& m, int targetCenterX);

// 지금 프레임의 모양과 들림 높이. gazeX < 0 이면 커서 없음
art::MossLook mossling_look(const Mossling& m, int tick, int* lift, int gazeX = -1);
