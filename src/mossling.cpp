#include "mossling.h"

void mossling_tick(Mossling& m, int minX, int maxX, bool sleepy, Rng& rng) {
    if (sleepy) {
        m.st = MState::Sleep;
        m.blinking = false;
        ++m.zzPhase;
        return;
    }
    if (m.st == MState::Sleep) { // 깨어남
        m.st = MState::Rest;
        m.timer = rng.range(8, 16);
    }
    if (--m.blinkIn <= 0) {
        m.blinking = true;
        m.blinkIn = rng.range(24, 40); // 3~5초
    } else {
        m.blinking = false;
    }
    if (m.st == MState::Walk) {
        m.x += m.dir;
        if (m.x <= minX) { m.x = minX; m.dir = 1; }
        if (m.x >= maxX) { m.x = maxX; m.dir = -1; }
        if (--m.timer <= 0) { m.st = MState::Rest; m.timer = rng.range(16, 48); }
    } else if (--m.timer <= 0) {
        m.st = MState::Walk;
        m.dir = (rng.next() & 1) ? 1 : -1;
        m.timer = rng.range(24, 80);
    }
    if (m.x < minX) m.x = minX; // 정원이 좁아졌을 때
    if (m.x > maxX) m.x = maxX;
}

art::MossLook mossling_look(const Mossling& m, int tick, int* lift) {
    art::MossLook o;
    o.v = m.variant;
    o.look = 1;
    *lift = 0;
    switch (m.st) {
    case MState::Walk: {
        bool step = tick % 2 != 0;
        o.sq = step ? 0 : -1;  // 늘어났다 눌렸다 — 통통 튐
        o.foot = step ? 1 : 2;
        o.sway = step ? 1 : 0;
        *lift = step ? 0 : 1;
        break;
    }
    case MState::Rest:
        o.sq = (tick % 10) < 7 ? 0 : 1; // 숨쉬기
        o.sway = (tick >> 2) % 2;
        break;
    case MState::Sleep:
        o.sq = 1;
        o.eyes = art::EYES_SLEEP;
        return o;
    }
    if (m.blinking) o.eyes = art::EYES_BLINK;
    return o;
}
