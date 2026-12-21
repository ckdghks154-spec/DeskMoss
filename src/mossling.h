#pragma once
// 모스링 상태 기계 — 순수 로직 (raylib·Win32 없음). 8Hz 로직 틱마다 한 번 tick().
#include <cstdint>

#include "art.h"

enum class MState { Walk, Rest, Sleep };

struct Mossling {
    int x = 0;          // 칸 왼쪽 위치 (내부 좌표)
    int dir = 1;        // 1 오른쪽, -1 왼쪽
    MState st = MState::Rest;
    int timer = 16;     // 현재 상태가 남은 틱
    int variant = 0;    // 이끼 색 0~3
    int blinkIn = 30;   // 다음 깜빡임까지 틱
    bool blinking = false;
    int zzPhase = 0;
};

struct Rng {
    uint32_t s;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    int range(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<uint32_t>(hi - lo + 1)); }
};

// minX~maxX: 칸 왼쪽이 움직일 수 있는 범위. sleepy: 입력이 5분 넘게 없음 (기획안 5.4)
void mossling_tick(Mossling& m, int minX, int maxX, bool sleepy, Rng& rng);

// 지금 프레임의 모양과 들림 높이
art::MossLook mossling_look(const Mossling& m, int tick, int* lift);
