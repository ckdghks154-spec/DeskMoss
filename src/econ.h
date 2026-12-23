#pragma once
// 경제 — 상수와 순수 계산 (기획안 5.2·5.3, R4). raylib·Win32 없음. tests/test_econ.cpp 가 검사한다.
// 2026-12 경제 개편(docs/design/economy-v2.md): 초반을 빠르게(시작 이슬·싼 첫 품목), 성장 업그레이드 5종을 더했다.
// 숫자를 바꾸면 tools/econ_sim.py 도 같이 고치고 이정표(첫 구매 1분, 12마리 약 12일 …)를 다시 확인한다.
#include <cstdint>

namespace econ {
// 획득
constexpr int kStartDew = 20;              // 새로 시작하면 바로 첫 품목(넓히기 12)을 살 수 있게
constexpr int kInputsPerDew = 40;          // 입력 40번 = 이슬 1개
constexpr double kPassiveSec = 60;         // PC 를 쓰는 중이면 60초마다 1개
constexpr double kActiveWindowSec = 300;   // 마지막 입력 후 5분 안이면 "쓰는 중"
constexpr int kMaxInputDewPerMin = 8;      // [R4] 분당 인정 입력 320번
constexpr int kSoftCapDew = 800;           // [R4] 하루 입력 이슬 800개 넘으면
constexpr int kSoftCapInputsPerDew = 80;   //      80번마다 1개
constexpr double kBonusPerMossling = 0.08; // 모스링 1마리당 +8% (더한다)
constexpr int kMaxMosslings = 12;
constexpr double kClickBonusCooldown = 2;  // 이슬 직접 클릭 +1, 2초 쿨다운

// 가격
int64_t price_expand(int bought);  // floor(12 × 1.38^n), 최대 16번
int64_t price_adopt(int bought);   // floor(30 × 1.52^n)
constexpr int kMaxExpand = 16;
constexpr int kMaxAdopt = kMaxMosslings - 1; // 처음 1마리 + 입양 11마리 = 12마리
constexpr int kGardenStartW = 64;            // 처음 이끼 폭
constexpr int kGardenStep = 16;              // 넓히기 1회 = +16px
constexpr int kGardenMaxW = kGardenStartW + kMaxExpand * kGardenStep; // 320

// 장식 8종 — 고정 가격 (기획안 5.3): 버섯·조약돌·등불·웅덩이·고사리·의자·풍차·온실
constexpr int kDecorCount = 8;
int64_t price_decor(int kind);     // kind 0~7, 범위 밖이면 -1

// 장식 효과 (놓여 있을 때만 켜짐 — garden_perks() 가 만든다). 기본값 = 장식 없음
constexpr double kMushroomCooldown = 300;   // 버섯 클릭 +3, 5분
constexpr int kMushroomDew = 3;
constexpr double kPuddleSec = 270;          // 물웅덩이: 자리 비운 동안 4분 30초마다 1방울 고임
constexpr int kPuddleMax = 20;              //   최대 20방울

// 성장 업그레이드 5종 (상점 '성장' 탭). 단계마다 값이 오르고 효과가 쌓인다. 순서 = 상점 칸 순서
constexpr int kUpgCount = 5;
enum Upg : int {
    kUpgHands,   // 부지런한 손: 입력 이슬 +10%/단계 (최대 10 → ×2)
    kUpgBreeze,  // 산들바람: 기본 이슬 간격 −6초/단계 (60 → 30초)
    kUpgPuddle,  // 깊은 웅덩이: 웅덩이 최대 +10 · 고이는 간격 −30초/단계 (물웅덩이 장식이 있어야)
    kUpgBowl,    // 큰 이슬 그릇: 하루 입력 이슬 상한 +100/단계
    kUpgFriends, // 다정한 이웃: 모스링 1마리당 보너스 +1%p/단계
};
inline constexpr int kUpgMax[kUpgCount] = {10, 5, 5, 5, 5};
int64_t price_upgrade(int kind, int level); // floor(기본가 × 배율^단계), 최대면 -1

struct Perks {
    double clickCooldown = kClickBonusCooldown; // 조약돌 → 1초
    double passiveSec = kPassiveSec;            // 풍차 ×0.85, 밤에 켠 등불 ÷1.25, 산들바람
    int softCapDew = kSoftCapDew;               // 고사리 +100, 큰 이슬 그릇
    double bonusPerMoss = kBonusPerMossling;    // 나무 의자 +1%p, 다정한 이웃
    double inputMult = 1;                       // 부지런한 손: 입력으로 생긴 이슬에만 곱한다
    double allMult = 1;                         // 별의 축복 · 도감 보너스: 입력·기본 이슬 모두에 곱한다
    bool mushroom = false;                      // 버섯 클릭 보너스
    bool puddle = false;                        // 물웅덩이 고임
    int puddleMax = kPuddleMax;                 // 깊은 웅덩이
    double puddleSec = kPuddleSec;
};
constexpr int kPuddleMaxAll = kPuddleMax + 10 * 5; // 업그레이드를 다 했을 때 (저장 값 검사용)
// 업그레이드 단계를 효과에 더한다 (장식 효과 위에)
void apply_upgrades(Perks& p, const int (&upg)[kUpgCount]);

struct State {
    int64_t dew = 0;          // 보유 이슬
    double frac = 0;          // 보너스 소수점 누적
    int pending = 0;          // 아직 50번이 안 된 입력
    int minuteIndex = -1;     // 분당 상한용 — 지금 몇 번째 분인가
    int minuteDew = 0;
    int dayKey = 0;           // 일일 소프트캡용 — yyyymmdd
    int dayInputDew = 0;
    double lastInput = -1e9;  // 초
    double passiveAcc = 0;
    double lastClickBonus = -1e9;
    int64_t totalInputs = 0;  // 누적 통계 (세이브·업적용)
    int64_t totalDew = 0;
    double nightSec = 0;      // 밤에 놓아둔 등불이 켜져 있던 누적 초 (업적용, 30분에서 멈춘다)
    int pets = 0;             // 모스링을 쓰다듬은 횟수 (업적용)
    uint32_t achDone = 0;     // 이미 달성한 업적 비트 (achievements.h 의 Ach 번호)
    double lastMushroom = -1e9; // 버섯 클릭 쿨다운
    int puddle = 0;             // 웅덩이에 고인 이슬 (클릭하면 수확)
    double puddleAcc = 0;
    int upg[kUpgCount] = {};    // 성장 업그레이드 단계
    int64_t stardust = 0;       // 별가루: 뽑기 중복으로 모으는 두 번째 재화 (stardust.h)
    int blessing = 0;           // 별의 축복 단계
    int luck = 0;               // 행운 단계 (확정 보정 4 → 3 → 2)
};

// 성장 업그레이드 하나를 산다. 성공하면 이슬을 빼고 단계 +1
enum class UpgBuy : uint8_t { Ok, NoDew, Maxed, BadKind };
UpgBuy buy_upgrade(State& s, int kind);

// 입력 n번이 들어왔다. now = 초, dayKey = 날짜. 반환: 새로 생긴 "기본" 이슬 방울 수 (화면에 떨어뜨릴 개수)
int on_inputs(State& s, int n, double now, int dayKey, int mosslings, const Perks& p = {});

// 시간이 dt 초 흘렀다. 쓰는 중이면 90초마다 1방울. 반환: 새 방울 수
// 쓰는 중이 아니면(자리 비움) 물웅덩이가 있을 때 웅덩이에 고인다
int on_time(State& s, double dt, double now, int mosslings, const Perks& p = {});

// 이슬을 직접 클릭. 쿨다운이 지났으면 +1 하고 true
bool on_click_dew(State& s, double now, const Perks& p = {});

// 버섯 클릭: 버섯이 놓여 있고 5분 쿨다운이 지났으면 +3 하고 true
bool on_click_mushroom(State& s, double now, const Perks& p);

// 물웅덩이 클릭: 고인 이슬을 모두 보유량에 더하고 그 수를 돌려준다
int collect_puddle(State& s);
} // namespace econ
