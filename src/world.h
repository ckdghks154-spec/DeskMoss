#pragma once
// 정원 속 움직이는 것들: 모스링, 떨어지는 이슬, 하트. 로직은 8Hz.
#include <cstdint>
#include <vector>

#include "mossling.h"

struct Dew {
    int x = 0;        // 스프라이트 왼쪽
    int lift = 0;     // 땅에서 얼마나 위에 있나 (0 이면 착지)
    int age = 0;      // 착지 후 틱
    int owner = -1;   // 줍으러 가는 모스링 번호
};

struct Heart {
    int x = 0, y = 0, age = 0;
};

struct Pop {
    int cx = 0;                // 반짝임 가운데 = 하트 가운데
    int x = 0, y = 0, age = 0; // "+1" 왼쪽 위
    bool plus = false;
};

// 뽑기 등장 연출 (기획서 6장 '뽑기 연출'): 씨앗이 떨어져(6틱) 등급 색으로 터진 뒤(6틱) 모스링이 나타난다
constexpr int kRevealTicks = 12;  // 1.5초
constexpr int kBadgeTicks = 20;   // NEW·★ 표시 2.5초
constexpr int kShineTicks = 16;   // 전설·히든: 정원을 가로지르는 빛 2초

struct Reveal {
    int x = 0;         // 씨앗이 떨어지는 곳 (모스링 칸 왼쪽)
    int t = kRevealTicks;
    int tier = 0;      // gacha::Tier
    int moss = -1;     // 나타날 모스링 번호 (-1: 정원에 안 오는 중복)
    bool isNew = false;
    int stars = 0;
};

struct World {
    std::vector<Mossling> moss;
    std::vector<Dew> dews;
    std::vector<Heart> hearts;
    std::vector<Pop> pops;
    int gazeX = -1; // 커서 x (내부 좌표), 띠 밖이면 -1
    std::vector<Reveal> reveals;
    int shineT = 0, shineTier = 0;
    Rng rng{1};
};

constexpr int kMaxDewsOnScreen = 8;  // [R4] 넘치는 방울은 그리지 않는다 (숫자는 이미 더함)
constexpr int kDewSinkTicks = 480;   // [R4] 60초 안에 안 주우면 스며든다

void world_init(World& w, int mosslings, uint32_t seed);
void world_add_mossling(World& w, int species = 0); // 입양: 정원에 1마리 추가 (최대 12마리). 종류는 뽑기 결과
void world_set_species(World& w, int index, int species); // 씨앗 주머니로 바꿔 데려옴 (하트)
// 뽑기 결과를 정원에: adopt 면 1마리 추가, 아니면(씨앗 주머니) 새 종류이거나 더 드문 종류일 때
// 가장 낮은 등급 모스링(같은 종류가 둘 이상이면 그쪽 먼저)과 바꾼다. 등급이 높을수록 하트가 많다
// stars: 뽑은 뒤 그 종류의 별 (NEW 가 아니면 ★ 표시)
void world_receive(World& w, int species, bool isNew, bool adopt, int stars = 1);
bool world_revealing(const World& w, int moss); // 그 모스링이 아직 등장 연출 중인가 (숨김·정지)
int world_moss_at(const World& w, int x, int y); // (x, y) 내부 좌표의 모스링 번호, 없으면 -1 (도감 데려오기 · 쓰다듬기)
void world_add_drops(World& w, int n);
int world_tick(World& w, bool sleepy); // 반환: 이번 틱에 모스링이 주운 이슬 수
struct Kit;
// kit 이 있으면 모스링마다 액세서리를 씌운다 (해금은 totalDew 기준)
// stars: 종류별 별(도감) — ★2·★3 모스링 주변 반짝임. 없으면 생략
void world_draw(const World& w, int tick, const Kit* kit = nullptr, long long totalDew = 0,
                const unsigned char* stars = nullptr);
bool world_all_asleep(const World& w);

// 클릭 판정: (x, y) 내부 좌표에 있는 이슬 번호, 없으면 -1
int world_dew_at(const World& w, int x, int y);
void world_pop_dew(World& w, int index, bool bonus); // 사라지며 하트 (+1 은 bonus 일 때만)

void world_pet(World& w, int index); // 하트 + 걷기·쉬기 중이면 2초쯤 멈춘다 (이슬이 떨어지면 주우러 간다)
void world_add_heart(World& w, int x);    // x 위 땅에서 하트가 떠오른다 (장식 클릭)
