#include "mossling.h"

namespace {
constexpr int kPickLen = 12;         // 줍기 연출 길이 (틱)
constexpr int kPickGrabAt = 6;       // 이 틱에 착지하며 줍는다
const int kJump[4] = {2, 4, 4, 2};   // 2~5틱 점프 높이

void toRest(Mossling& m, Rng& rng) {
    m.st = MState::Rest;
    m.timer = rng.range(16, 48);
    m.targetX = -1;
}
} // namespace

bool mossling_seek(Mossling& m, int targetCenterX) {
    if (m.st != MState::Walk && m.st != MState::Rest) return false;
    m.st = MState::Seek;
    m.targetX = targetCenterX;
    return true;
}

void mossling_tick(Mossling& m, int minX, int maxX, bool sleepy, Rng& rng) {
    m.picked = false;
    if (sleepy && m.st != MState::Pick) {
        m.st = MState::Sleep;
        m.targetX = -1;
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
    switch (m.st) {
    case MState::Walk:
        m.x += m.dir;
        if (m.x <= minX) { m.x = minX; m.dir = 1; }
        if (m.x >= maxX) { m.x = maxX; m.dir = -1; }
        if (--m.timer <= 0) toRest(m, rng);
        break;
    case MState::Rest:
        if (--m.timer <= 0) {
            m.st = MState::Walk;
            m.dir = (rng.next() & 1) ? 1 : -1;
            m.timer = rng.range(24, 80);
        }
        break;
    case MState::Seek: {
        int d = m.targetX - (m.x + kMossCenter);
        if (d >= -1 && d <= 1) { m.st = MState::Pick; m.pickT = 0; break; }
        m.dir = d > 0 ? 1 : -1;
        m.x += m.dir;
        if (m.x < minX || m.x > maxX) toRest(m, rng); // 닿을 수 없는 곳
        break;
    }
    case MState::Pick:
        if (++m.pickT == kPickGrabAt) m.picked = true;
        if (m.pickT >= kPickLen) toRest(m, rng);
        break;
    case MState::Sleep:
        break;
    }
    if (m.x < minX) m.x = minX; // 정원이 좁아졌을 때
    if (m.x > maxX) m.x = maxX;
}

art::MossLook mossling_look(const Mossling& m, int tick, int* lift, int gazeX) {
    art::MossLook o;
    o.v = m.variant;
    o.look = 1;
    *lift = 0;
    switch (m.st) {
    case MState::Walk:
    case MState::Seek: {
        bool step = tick % 2 != 0;
        o.sq = step ? 0 : -1; // 늘어났다 눌렸다 — 통통 튐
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
    case MState::Pick: {
        int p = m.pickT;
        if (p < 2) o.sq = 1;                                     // 웅크림
        else if (p < 6) { o.sq = -1; *lift = kJump[p - 2]; }     // 점프
        else if (p == 6) { o.sq = 1; o.eyes = art::EYES_HAPPY; } // 착지하며 줍기
        else { o.sq = (p % 2) ? 0 : 1; o.eyes = art::EYES_HAPPY; }
        o.sway = p % 2;
        return o;
    }
    }
    // 스프라이트가 dir<0 일 때 좌우 반전되므로 시선 부호도 뒤집는다
    if ((m.st == MState::Walk || m.st == MState::Rest) && gazeX >= 0) {
        int d = gazeX - (m.x + kMossCenter);
        o.look = d > 4 ? m.dir : (d < -4 ? -m.dir : 0);
    }
    if (m.blinking) o.eyes = art::EYES_BLINK;
    return o;
}
