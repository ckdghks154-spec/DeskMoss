#include "world.h"

#include "gacha.h"
#include "growth.h"
#include "kit.h"

#include <cstdlib>

#include "art.h"
#include "econ.h"

namespace {
constexpr int kDewW = 6, kDewH = 7;   // 굽고 난 이슬 스프라이트 크기 (외곽선 포함)
constexpr int kFallFrom = 40;
constexpr int kFallSpeed = 3;

int minX() { return art::garden_x0() + 2; }
int maxX() { return art::W - art::mossling_size() - 1; }

void release(World& w, Dew& d) {
    if (d.owner >= 0 && d.owner < static_cast<int>(w.moss.size())) {
        Mossling& m = w.moss[d.owner];
        if (m.st == MState::Seek) { m.st = MState::Rest; m.timer = 8; m.targetX = -1; }
    }
    d.owner = -1;
}

void addHeart(World& w, int x) {
    Heart h;
    h.x = x;
    h.y = art::surface_y(x) - 22;
    w.hearts.push_back(h);
}

constexpr int kHeartW = 7, kPlusW = 9; // 외곽선 포함

void addPop(World& w, int heartX, bool plus) {
    Pop p;
    p.cx = heartX + kHeartW / 2;
    p.x = heartX + kHeartW;
    if (p.x + kPlusW > art::W) p.x = heartX - kPlusW; // 오른쪽 끝이면 하트 왼쪽에
    p.y = art::surface_y(p.cx) - 21;
    p.plus = plus;
    w.pops.push_back(p);
}

// 착지했고 아직 주인이 없는 이슬을 가장 가까운 한가한 모스링에게
void assign(World& w) {
    for (size_t i = 0; i < w.dews.size(); ++i) {
        Dew& d = w.dews[i];
        if (d.lift > 0 || d.owner >= 0) continue;
        int center = d.x + kDewW / 2, best = -1, bestDist = 1 << 30;
        for (size_t k = 0; k < w.moss.size(); ++k) {
            const Mossling& m = w.moss[k];
            if (m.st != MState::Walk && m.st != MState::Rest) continue;
            int dist = std::abs(m.x + kMossCenter - center);
            if (dist < bestDist) { bestDist = dist; best = static_cast<int>(k); }
        }
        if (best >= 0 && mossling_seek(w.moss[best], center)) d.owner = best;
    }
}
} // namespace

void world_init(World& w, int count, uint32_t seed) {
    w.rng.s = seed | 1u;
    w.moss.assign(count, Mossling{});
    int span = art::W - art::garden_x0() - 26;
    for (int i = 0; i < count; ++i) {
        Mossling& m = w.moss[i];
        m.species = i % gacha::kCommon; // 개발용 --mosslings 는 일반을 차례로
        m.variant = gacha::moss_variant(m.species);
        m.x = minX() + 2 + (span > 0 ? i * span / count : 0);
        m.timer = w.rng.range(8, 24);
    }
}

void world_add_mossling(World& w, int species) {
    if (w.moss.size() >= static_cast<size_t>(econ::kMaxMosslings)) return;
    Mossling m;
    m.species = species;
    m.variant = gacha::moss_variant(species);
    int lo = minX() + 2, hi = art::W - art::mossling_size() - 3;
    if (hi < lo) hi = lo;
    m.x = w.rng.range(lo, hi);
    m.dir = w.rng.range(0, 1) ? 1 : -1;
    m.timer = w.rng.range(8, 24);
    w.moss.push_back(m);
}

void world_add_drops(World& w, int n) {
    for (int i = 0; i < n && static_cast<int>(w.dews.size()) < kMaxDewsOnScreen; ++i) {
        Dew d;
        d.x = w.rng.range(art::garden_x0() + 4, art::W - kDewW - 2);
        d.lift = kFallFrom + w.rng.range(0, 6);
        w.dews.push_back(d);
    }
}

int world_tick(World& w, bool sleepy) {
    int picked = 0;
    for (size_t i = 0; i < w.moss.size(); ++i) {
        Mossling& m = w.moss[i];
        if (m.badgeT > 0) --m.badgeT;
        if (world_revealing(w, static_cast<int>(i))) continue; // 등장 연출 중엔 멈춰 있다
        mossling_tick(m, minX(), maxX(), sleepy, w.rng);
        if (!sleepy) m.togetherSec += 1.0 / 8; // 8Hz 틱 — 깨어 있을 때만 자란다
    }
    for (size_t i = 0; i < w.reveals.size();) { // 연출이 끝나면 NEW·★ 표시
        Reveal& r = w.reveals[i];
        if (--r.t > 0) { ++i; continue; }
        if (r.moss >= 0 && r.moss < static_cast<int>(w.moss.size())) {
            Mossling& m = w.moss[r.moss];
            m.badgeT = kBadgeTicks;
            m.badgeNew = r.isNew;
            m.badgeStars = r.stars;
        }
        w.reveals.erase(w.reveals.begin() + static_cast<long>(i));
    }
    if (w.shineT > 0) --w.shineT;

    // 주운 이슬 처리
    for (size_t k = 0; k < w.moss.size(); ++k) {
        if (!w.moss[k].picked) continue;
        for (size_t i = 0; i < w.dews.size(); ++i)
            if (w.dews[i].owner == static_cast<int>(k)) {
                addHeart(w, w.moss[k].x + 7);
                addPop(w, w.moss[k].x + 7, true);
                w.dews.erase(w.dews.begin() + static_cast<long>(i));
                ++picked;
                break;
            }
    }
    // 떨어지기, 스며들기, 주인이 다른 일을 하게 된 이슬 풀어 주기
    for (size_t i = 0; i < w.dews.size();) {
        Dew& d = w.dews[i];
        if (d.lift > 0) {
            d.lift -= kFallSpeed;
            if (d.lift < 0) d.lift = 0;
        } else if (++d.age >= kDewSinkTicks) {
            release(w, d);
            w.dews.erase(w.dews.begin() + static_cast<long>(i));
            continue;
        }
        if (d.owner >= 0) {
            MState st = w.moss[d.owner].st;
            if (st != MState::Seek && st != MState::Pick) d.owner = -1;
        }
        ++i;
    }
    if (!sleepy) assign(w);

    for (size_t i = 0; i < w.hearts.size();) {
        if (++w.hearts[i].age > 10) w.hearts.erase(w.hearts.begin() + static_cast<long>(i));
        else ++i;
    }
    for (size_t i = 0; i < w.pops.size();) {
        if (++w.pops[i].age >= 8) w.pops.erase(w.pops.begin() + static_cast<long>(i));
        else ++i;
    }
    return picked;
}

void world_draw(const World& w, int tick, const Kit* kit, long long /*totalDew: 예전 해금 기준, 지금은 안 씀*/, const unsigned char* stars) {
    for (const Dew& d : w.dews) {
        bool twinkle = d.lift == 0 && ((tick + d.x) % 12) < 2;
        art::draw_on_ground(twinkle ? art::DEW_T : art::DEW, d.x, d.lift);
    }
    for (size_t i = 0; i < w.moss.size(); ++i) {
        const Mossling& m = w.moss[i];
        if (world_revealing(w, static_cast<int>(i))) continue; // 씨앗 연출이 끝나야 보인다
        int lift = 0;
        art::MossLook look = mossling_look(m, tick, &lift, w.gazeX);
        const int tier = gacha::tier_of(m.species);
        art::draw_tier_aura(tier, m.x, lift, tick + static_cast<int>(i) * 5, true); // 전설·히든 발밑 빛
        if (art::creature_has(m.species)) { // 희귀 이상: 다른 생물
            const bool closed = look.eyes == art::EYES_SLEEP || look.eyes == art::EYES_BLINK;
            art::draw_creature(m.species, m.x, lift, look.foot != 0, closed, m.dir < 0, tick + static_cast<int>(i) * 11);
        } else {
            look.sprout = !art::species_has_head(m.species);
            art::draw_mossling(look, m.x, lift, m.dir < 0);
            art::draw_species_head(m.species, m.x, lift, look.sq, m.dir < 0, tick);
        }
        art::draw_growth(growth_stage(m.togetherSec), m.x, m.dir < 0);
        if (kit) art::draw_accessory(kit_acc_for(*kit, static_cast<int>(i)), m.x, lift, m.dir < 0);
        if (stars) art::draw_star_aura(stars[m.species], m.x, lift, tick + static_cast<int>(i) * 7);
        art::draw_tier_aura(tier, m.x, lift, tick + static_cast<int>(i) * 5, false);
        if (m.badgeT > 0) art::draw_badge(m.badgeNew, m.badgeStars, m.x, lift);
        if (m.st == MState::Sleep)
            for (int k = 0; k < 2; ++k) { // Zz 2개를 8px 띄워 겹치지 않게 (Q9)
                int q = (m.zzPhase + k * 8) % 16;
                if (q < 14) art::draw(art::ZZ, m.x + 13 + ((q / 4) % 2), art::surface_y(m.x + 10) - 20 - q);
            }
    }
    for (const Heart& h : w.hearts) art::draw(art::HEART, h.x, h.y - h.age);
    for (const Pop& p : w.pops) {
        art::draw_sparkle(p.cx, p.y + 1, p.age);
        if (p.plus) art::draw(art::PLUS_ONE, p.x, p.y - p.age);
    }
    for (const Reveal& r : w.reveals) art::draw_reveal(r.x, kRevealTicks - r.t, r.tier, tick);
    if (w.shineT > 0) art::draw_shine(kShineTicks - w.shineT, w.shineTier);
}

bool world_all_asleep(const World& w) {
    for (const Mossling& m : w.moss)
        if (m.st != MState::Sleep) return false;
    return !w.moss.empty();
}

int world_dew_at(const World& w, int x, int y) {
    for (size_t i = 0; i < w.dews.size(); ++i) {
        const Dew& d = w.dews[i];
        int top = art::surface_y(d.x + kDewW / 2) - kDewH + 1 - d.lift;
        if (x >= d.x - 1 && x < d.x + kDewW + 1 && y >= top - 1 && y < top + kDewH + 1) return static_cast<int>(i);
    }
    return -1;
}

void world_pop_dew(World& w, int index, bool bonus) {
    if (index < 0 || index >= static_cast<int>(w.dews.size())) return;
    Dew& d = w.dews[index];
    release(w, d);
    addHeart(w, d.x);
    addPop(w, d.x, bonus);
    w.dews.erase(w.dews.begin() + index);
}

void world_pet(World& w, int index) {
    if (index < 0 || index >= static_cast<int>(w.moss.size())) return;
    Mossling& m = w.moss[index];
    addHeart(w, m.x + 7);
    // 쓰다듬는 동안 손 밑에서 걸어 나가지 않게 2초 멈춘다
    if (m.st == MState::Walk || m.st == MState::Rest) {
        m.st = MState::Rest;
        m.timer = 16;
    }
}

void world_add_heart(World& w, int x) { addHeart(w, x); }

void world_set_species(World& w, int index, int species) {
    if (index < 0 || index >= static_cast<int>(w.moss.size())) return;
    w.moss[index].species = species;
    w.moss[index].variant = gacha::moss_variant(species);
    w.moss[index].togetherSec = 0; // 다른 모스링이 온 것
    addHeart(w, w.moss[index].x + 10);
}

int world_moss_at(const World& w, int x, int y) {
    for (int i = static_cast<int>(w.moss.size()) - 1; i >= 0; --i) { // 앞에 그려진 것부터
        if (world_revealing(w, i)) continue; // 아직 안 보이는 모스링은 못 누른다
        const int mx = w.moss[i].x, top = art::surface_y(mx + 10) - 20;
        if (x >= mx && x < mx + 20 && y >= top && y <= top + 21) return i;
    }
    return -1;
}

bool world_revealing(const World& w, int moss) {
    for (const Reveal& r : w.reveals)
        if (r.moss == moss && r.t > 0) return true;
    return false;
}

void world_receive(World& w, int species, bool isNew, bool adopt, int stars) {
    const int tier = static_cast<int>(gacha::tier_of(species));
    int at = -1;
    bool arrives = false; // 정원에 (새로) 나타나는가 → 씨앗 연출
    if (adopt) {
        world_add_mossling(w, species);
        at = static_cast<int>(w.moss.size()) - 1;
        arrives = true;
    } else {
        int low = -1;
        for (int i = 0; i < static_cast<int>(w.moss.size()); ++i) {
            int dup = 0;
            for (const Mossling& o : w.moss) dup += o.species == w.moss[i].species;
            const int ti = gacha::tier_of(w.moss[i].species), tl = low < 0 ? 99 : gacha::tier_of(w.moss[low].species);
            if (low < 0 || ti < tl || (ti == tl && dup > 1)) low = i;
        }
        const bool rarer = low >= 0 && tier > gacha::tier_of(w.moss[low].species);
        const bool fits = low >= 0 && tier >= gacha::tier_of(w.moss[low].species);
        if (rarer || (isNew && fits)) {
            w.moss[low].species = species;
            w.moss[low].togetherSec = 0; // 새로 온 모스링
            w.moss[low].variant = gacha::moss_variant(species);
            at = low;
            arrives = true;
        } else {
            for (int i = 0; i < static_cast<int>(w.moss.size()) && at < 0; ++i)
                if (w.moss[i].species == species) at = i; // 중복: 그 모스링 위에 ★
        }
    }
    if (tier >= gacha::Legend) { w.shineT = kShineTicks; w.shineTier = tier; } // 전설·히든은 빛이 지나간다
    if (arrives || at < 0) { // 정원에 오거나, 정원에 없는 종류의 중복이면 빈 곳에 씨앗만
        Reveal r;
        r.x = at >= 0 ? w.moss[at].x : w.rng.range(minX() + 2, art::W - art::mossling_size() - 3);
        r.tier = tier;
        r.moss = at;
        r.isNew = isNew;
        r.stars = stars;
        w.reveals.push_back(r);
        return;
    }
    Mossling& m = w.moss[at]; // 정원에 있는 종류의 중복: 바로 ★
    m.badgeT = kBadgeTicks;
    m.badgeNew = false;
    m.badgeStars = stars;
    addHeart(w, m.x + 8);
}
