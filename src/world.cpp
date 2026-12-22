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
    for (Mossling& m : w.moss) {
        mossling_tick(m, minX(), maxX(), sleepy, w.rng);
        if (!sleepy) m.togetherSec += 1.0 / 8; // 8Hz 틱 — 깨어 있을 때만 자란다
    }

    // 주운 이슬 처리
    for (size_t k = 0; k < w.moss.size(); ++k) {
        if (!w.moss[k].picked) continue;
        for (size_t i = 0; i < w.dews.size(); ++i)
            if (w.dews[i].owner == static_cast<int>(k)) {
                addHeart(w, w.moss[k].x + 7);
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
    return picked;
}

void world_draw(const World& w, int tick, const Kit* kit, long long totalDew) {
    for (const Dew& d : w.dews) {
        bool twinkle = d.lift == 0 && ((tick + d.x) % 12) < 2;
        art::draw_on_ground(twinkle ? art::DEW_T : art::DEW, d.x, d.lift);
    }
    for (size_t i = 0; i < w.moss.size(); ++i) {
        const Mossling& m = w.moss[i];
        int lift = 0;
        art::MossLook look = mossling_look(m, tick, &lift);
        look.sprout = !art::species_has_head(m.species);
        art::draw_mossling(look, m.x, lift, m.dir < 0);
        art::draw_species_head(m.species, m.x, lift, look.sq, m.dir < 0, tick);
        art::draw_growth(growth_stage(m.togetherSec), m.x, m.dir < 0);
        if (kit) art::draw_accessory(kit_acc_for(*kit, static_cast<int>(i), totalDew), m.x, lift, m.dir < 0);
        if (m.st == MState::Sleep)
            for (int k = 0; k < 2; ++k) { // Zz 2개를 8px 띄워 겹치지 않게 (Q9)
                int q = (m.zzPhase + k * 8) % 16;
                if (q < 14) art::draw(art::ZZ, m.x + 13 + ((q / 4) % 2), art::surface_y(m.x + 10) - 20 - q);
            }
    }
    for (const Heart& h : w.hearts) art::draw(art::HEART, h.x, h.y - h.age);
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

void world_pop_dew(World& w, int index) {
    if (index < 0 || index >= static_cast<int>(w.dews.size())) return;
    Dew& d = w.dews[index];
    release(w, d);
    addHeart(w, d.x);
    w.dews.erase(w.dews.begin() + index);
}

void world_add_heart(World& w, int x) { addHeart(w, x); }

void world_set_species(World& w, int index, int species) {
    if (index < 0 || index >= static_cast<int>(w.moss.size())) return;
    w.moss[index].species = species;
    w.moss[index].variant = gacha::moss_variant(species);
    addHeart(w, w.moss[index].x + 10);
}

void world_receive(World& w, int species, bool isNew, bool adopt) {
    const int hearts = 1 + static_cast<int>(gacha::tier_of(species));
    int at = -1;
    if (adopt) {
        world_add_mossling(w, species);
        at = static_cast<int>(w.moss.size()) - 1;
    } else {
        int low = -1;
        for (int i = 0; i < static_cast<int>(w.moss.size()); ++i) {
            int dup = 0;
            for (const Mossling& o : w.moss) dup += o.species == w.moss[i].species;
            const int ti = gacha::tier_of(w.moss[i].species), tl = low < 0 ? 99 : gacha::tier_of(w.moss[low].species);
            if (low < 0 || ti < tl || (ti == tl && dup > 1)) low = i;
        }
        const bool rarer = low >= 0 && gacha::tier_of(species) > gacha::tier_of(w.moss[low].species);
        const bool fits = low >= 0 && gacha::tier_of(species) >= gacha::tier_of(w.moss[low].species);
        if (rarer || (isNew && fits)) {
            w.moss[low].species = species;
            w.moss[low].togetherSec = 0; // 새로 온 모스링
            w.moss[low].variant = gacha::moss_variant(species);
            at = low;
        } else {
            for (int i = 0; i < static_cast<int>(w.moss.size()) && at < 0; ++i)
                if (w.moss[i].species == species) at = i; // 중복: 그 모스링 위에 하트 (별이 올랐다)
        }
    }
    if (at < 0) return; // 정원에 없는 종류의 중복 — 도감에만 별
    for (int k = 0; k < hearts; ++k) addHeart(w, w.moss[at].x + 6 + k * 4);
}
