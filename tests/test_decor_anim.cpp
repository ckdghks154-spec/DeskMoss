// 장식 8종 움직임 시간표 검사 (decor_anim.h + decor_frames.h).
#include <cstdio>
#include <cstring>

#include "../src/decor_anim.h"
#include "../src/decor_frames.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

namespace {
constexpr int kTMax = 20000;

struct State {
    int frame = 0;
    int n = 0;
    DecorExtra fx[kMaxDecorExtra];
};

State state_at(int kind, int t, bool night) {
    State s;
    s.frame = decor_frame(kind, t);
    s.n = decor_extra(kind, t, night, s.fx);
    for (int i = s.n; i < kMaxDecorExtra; ++i) s.fx[i] = {};
    return s;
}

bool same_state(const State& a, const State& b) {
    if (a.frame != b.frame || a.n != b.n) return false;
    for (int i = 0; i < a.n; ++i) {
        const DecorExtra& x = a.fx[i];
        const DecorExtra& y = b.fx[i];
        if (x.sprite != y.sprite || x.x != y.x || x.y != y.y || x.flip != y.flip || x.behind != y.behind) return false;
    }
    return true;
}

bool quiet_at(int kind, int t, bool night) {
    if (decor_frame(kind, t) != 0) return false;
    DecorExtra fx[kMaxDecorExtra];
    return decor_extra(kind, t, night, fx) == 0;
}

bool is_fly_sprite(int sprite) { return sprite == FX_S_BIRD_FLY_A || sprite == FX_S_BIRD_FLY_B; }
} // namespace

int main() {
    // a. 프레임 번호 범위와 모든 프레임 사용
    for (int k = 0; k < DECOR_K_COUNT; ++k) {
        bool rangeOk = true, used[5] = {};
        for (int t = 0; t <= kTMax; ++t) {
            const int f = decor_frame(k, t);
            if (f < 0 || f >= spr::kDecorFrames[k]) rangeOk = false;
            else used[f] = true;
        }
        bool allUsed = true;
        for (int f = 0; f < spr::kDecorFrames[k]; ++f)
            if (!used[f]) allUsed = false;
        CHECK(rangeOk);
        CHECK(allUsed);
    }

    // b. 곁들임 개수·스프라이트 범위와 모든 FX_S_ 사용 (낮·밤)
    bool usedFx[FX_S_COUNT] = {};
    for (int k = 0; k < DECOR_K_COUNT; ++k) {
        bool ok = true;
        for (int phase = 0; phase < 2; ++phase) {
            const bool night = phase == 1;
            for (int t = 0; t <= kTMax; ++t) {
                DecorExtra fx[kMaxDecorExtra];
                const int n = decor_extra(k, t, night, fx);
                if (n < 0 || n > kMaxDecorExtra) ok = false;
                const int lim = n < 0 ? 0 : (n > kMaxDecorExtra ? kMaxDecorExtra : n);
                for (int i = 0; i < lim; ++i) {
                    if (fx[i].sprite < 0 || fx[i].sprite >= FX_S_COUNT) ok = false;
                    else usedFx[fx[i].sprite] = true;
                }
            }
        }
        CHECK(ok);
    }
    bool allFxUsed = true;
    for (int s = 0; s < FX_S_COUNT; ++s)
        if (!usedFx[s]) allFxUsed = false;
    CHECK(allFxUsed);

    // c. 낮·밤 모두 200틱 창 안에서 프레임이나 곁들임이 바뀐다
    for (int k = 0; k < DECOR_K_COUNT; ++k) {
        for (int phase = 0; phase < 2; ++phase) {
            const bool night = phase == 1;
            bool moves = true;
            int run = 1;
            State prev = state_at(k, 0, night);
            for (int t = 1; t <= kTMax; ++t) {
                State cur = state_at(k, t, night);
                run = same_state(prev, cur) ? run + 1 : 1;
                if (run >= 200) {
                    moves = false;
                    break;
                }
                prev = cur;
            }
            CHECK(moves);
        }
    }

    // d. 조용한 모습(프레임 0 + 곁들임 없음)의 비율 (낮 기준)
    struct QuietCase {
        int kind;
        double need;
    };
    const QuietCase quiet[] = {
        {DECOR_K_MUSH, 0.40}, {DECOR_K_PUDDLE, 0.40}, {DECOR_K_FERN, 0.40}, {DECOR_K_GREENHOUSE, 0.40},
        {DECOR_K_BENCH, 0.50},
    };
    for (const QuietCase& q : quiet) {
        int count = 0;
        for (int t = 0; t <= kTMax; ++t)
            if (quiet_at(q.kind, t, false)) ++count;
        const double share = static_cast<double>(count) / (kTMax + 1);
        if (share < q.need)
            std::printf("decor_anim: 조용한 비율 kind=%d %.2f%% (기준 %.0f%%)\n", q.kind, share * 100.0, q.need * 100.0);
        CHECK(share >= q.need);
    }

    // e. 프레임 격자 폭·길이·글자
    const char* const allowed[DECOR_K_COUNT] = {"RrStT", "sS", "mMLlW", "wWg", "hlmd", "Wwd", "BbHWwd", "GgsFf"};
    for (int k = 0; k < DECOR_K_COUNT; ++k) {
        bool sameWidth = true, rowsEqual = true, charsOk = true;
        int kindW = -1;
        for (int f = 0; f < spr::kDecorFrames[k]; ++f) {
            const spr::Grid& g = spr::DECOR_FRAMES[k][f];
            const int frameW = static_cast<int>(std::strlen(g.rows[0]));
            if (kindW < 0) kindW = frameW;
            else if (frameW != kindW) sameWidth = false;
            for (int y = 0; y < g.n; ++y) {
                const int len = static_cast<int>(std::strlen(g.rows[y]));
                if (len != frameW) rowsEqual = false;
                for (int x = 0; x < len; ++x)
                    if (g.rows[y][x] != '.' && !std::strchr(allowed[k], g.rows[y][x])) charsOk = false;
            }
        }
        CHECK(sameWidth && rowsEqual);
        CHECK(kindW + 2 <= 16);
        CHECK(charsOk);
    }

    // f. 벤치의 새: 띠 위쪽 밖에서 들어오고 나간다 (불쑥 나타나지 않는다). 한 바퀴가 끝날 때는 없다
    // 땅이 가장 낮은 곳은 y 40 (art_env.cpp surfaceAt 35 + 최대 5). 새는 5줄, 벤치는 11줄 (모두 외곽선 포함)
    auto aboveStrip = [](const DecorExtra& e) { return 40 - 11 + 1 + e.y + 5 - 1 < 0; };
    DecorExtra in[kMaxDecorExtra], away[kMaxDecorExtra], none[kMaxDecorExtra];
    int last = 199;
    while (last > 0 && decor_extra(DECOR_K_BENCH, last, false, away) == 0) --last;
    CHECK(decor_extra(DECOR_K_BENCH, 0, false, in) == 1 && is_fly_sprite(in[0].sprite) && aboveStrip(in[0]));
    CHECK(is_fly_sprite(away[0].sprite) && aboveStrip(away[0]));
    CHECK(decor_extra(DECOR_K_BENCH, 199, false, none) == 0);

    // g. 조약돌의 무당벌레는 돌 뒤에서 나타나고 돌 뒤로 사라진다
    auto behindStone = [](const DecorExtra& e) { return e.behind && e.x >= 2 && e.x <= 4 && e.y == 2; };
    DecorExtra bug[kMaxDecorExtra];
    int gone = 159;
    while (gone > 0 && decor_extra(DECOR_K_PEBBLE, gone, false, bug) == 0) --gone;
    CHECK(gone < 159 && behindStone(bug[0]));
    CHECK(decor_extra(DECOR_K_PEBBLE, 0, false, bug) == 1 && behindStone(bug[0]));

    std::printf("decor_anim: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
