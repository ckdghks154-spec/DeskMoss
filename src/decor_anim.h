#pragma once
// 장식 8종의 움직임 시간표 — 순수 정수 로직 (8Hz 틱, raylib 없음). 그림은 decor_frames.h.
// 화면 구석에서 온종일 도는 게임이라 풍차 말고는 대부분의 시간을 가만히 둔다.
// 곁들임에 반투명을 쓰지 않는다: 투명 창 위에서는 밝은 배경일 때 회색 얼룩으로 보인다.
enum DecorKind { DECOR_K_MUSH, DECOR_K_PEBBLE, DECOR_K_LANTERN, DECOR_K_PUDDLE, DECOR_K_FERN, DECOR_K_BENCH,
                 DECOR_K_WINDMILL, DECOR_K_GREENHOUSE, DECOR_K_COUNT };

enum DecorExtraSprite { FX_S_BUG, FX_S_BIRD, FX_S_BIRD_FLY_A, FX_S_BIRD_FLY_B, FX_S_BIRD_SLEEP_A, FX_S_BIRD_SLEEP_B,
                     FX_S_SPORE, FX_S_PUFF_S, FX_S_PUFF_L, FX_S_COUNT };

// 곁들임 하나. x·y 는 장식 0번 프레임(외곽선 포함) 왼쪽 위에서 잰 거리
struct DecorExtra {
    int sprite = 0;
    int x = 0, y = 0;
    bool flip = false;
    bool behind = false; // 장식보다 먼저 그린다 (뒤에서 걸어 나오고 뒤로 들어간다)
};
constexpr int kMaxDecorExtra = 3;

// 칸마다 박자를 어긋나게 해 같은 장식이 한꺼번에 움직이지 않는다
inline int decor_phase(int tick, int cell) { return tick + cell * 37; }

inline int decor_frame(int kind, int t) {
    switch (kind) {
    case DECOR_K_MUSH: return t % 56 < 2 ? 1 : 0; // 7초마다 한 번 움찔
    case DECOR_K_LANTERN: {
        constexpr int kFlicker[16] = {0, 0, 1, 0, 2, 0, 0, 1, 0, 0, 0, 2, 1, 0, 0, 0};
        return kFlicker[t / 3 % 16];
    }
    case DECOR_K_PUDDLE: { // 빛이 건너갔다 돌아오고, 잠시 뒤 물방울 고리
        const int p = t % 72;
        if (p >= 40 && p < 49) return p >= 43 && p < 46 ? 2 : 1;
        if (p >= 58 && p < 63) return p < 60 ? 3 : 4;
        return 0;
    }
    case DECOR_K_FERN: {
        constexpr int kSway[10] = {0, 0, 1, 1, 0, 0, 2, 0, 0, 0};
        return kSway[t / 4 % 10];
    }
    case DECOR_K_WINDMILL: return t / 2 % 4; // 1초에 90도
    default: return 0;
    }
}

// 등불 밤 빛살 단계 (1 보통, 2 불꽃이 커질 때) — 불꽃 프레임과 같이 움직인다
inline int decor_glow(int t) { return decor_frame(DECOR_K_LANTERN, t) == 1 ? 2 : 1; }

// out 에 곁들임을 채우고 개수를 돌려준다 (0 ~ kMaxDecorExtra)
inline int decor_extra(int kind, int t, bool night, DecorExtra* out) {
    int n = 0;
    if (kind == DECOR_K_MUSH) { // 움찔한 뒤 포자 세 알이 떠오른다
        const int age = t % 56 - 2;
        if (age < 0 || age >= 10) return 0;
        constexpr int kX[3] = {0, 4, 8}, kY[3] = {-1, -3, -2};
        for (int i = 0; i < 3; ++i)
            out[n++] = {FX_S_SPORE, kX[i], kY[i] - age / 2, false};
    } else if (kind == DECOR_K_PEBBLE) { // 무당벌레가 돌 뒤에서 나와 돌을 넘고 다시 뒤로 들어간다. 비탈에서 쉰다
        constexpr int kSteps = 18, kBack = 3; // 앞뒤 kBack 걸음은 돌 뒤
        constexpr int kX[kSteps] = {3, 1, -1, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 6, 4, 3};
        constexpr int kY[kSteps] = {2, 2, 2, 2, 1, 0, -1, -2, -3, -3, -3, -2, -1, 0, 2, 2, 2, 2};
        constexpr int kStep = 3, kRest = 24, kRestAt = 6 * kStep;
        int p = t % 160;
        if (p >= kRestAt + kRest) p -= kRest;
        else if (p > kRestAt) p = kRestAt;
        const int c = p / kStep;
        if (c >= kSteps) return 0;
        const bool behind = c < kBack || c >= kSteps - kBack;
        out[n++] = {FX_S_BUG, kX[c], kY[c], behind, behind};
    } else if (kind == DECOR_K_BENCH) {
        constexpr int kX = 3, kY = -5, kFly = 15; // kFly: 땅이 가장 낮은 곳(y 40)에서도 띠 밖에서 시작하는 걸음 수
        if (night) { // 밤에는 내내 잔다. 낮밤이 바뀌는 순간은 화면 전체 색이 함께 바뀐다
            out[n++] = {t % 24 < 8 ? FX_S_BIRD_SLEEP_B : FX_S_BIRD_SLEEP_A, kX - 1, kY, false};
            return n;
        }
        const int p = t % 200; // 25초마다 띠 위쪽 밖에서 날아와 8초쯤 앉았다 간다
        const int wing = p % 2 ? FX_S_BIRD_FLY_A : FX_S_BIRD_FLY_B;
        if (p < kFly) out[n++] = {wing, kX - 2 * (kFly - p), kY - 2 * (kFly - p), false};
        else if (p < 72) out[n++] = {FX_S_BIRD, kX, p == 50 ? kY - 1 : kY, p >= 28 && p < 50};
        else if (p < 72 + kFly) out[n++] = {wing, kX + 2 * (p - 71), kY - 2 * (p - 71), false};
    } else if (kind == DECOR_K_GREENHOUSE) { // 지붕 위로 김이 한 방울씩 피어올라 커진다
        constexpr int kDrift[5] = {0, 0, 1, 1, 0};
        const int age = t % 48;
        if (age < 20) out[n++] = {age < 6 ? FX_S_PUFF_S : FX_S_PUFF_L, 5 + kDrift[age / 4], -5 - age / 2, false};
    }
    return n;
}
