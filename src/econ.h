#pragma once
// 경제 — 상수와 순수 계산 (기획안 5.2·5.3, R4). raylib·Win32 없음. tests/test_econ.cpp 가 검사한다.
#include <cstdint>

namespace econ {
// 획득
constexpr int kInputsPerDew = 50;          // 입력 50번 = 이슬 1개
constexpr double kPassiveSec = 90;         // PC 를 쓰는 중이면 90초마다 1개
constexpr double kActiveWindowSec = 300;   // 마지막 입력 후 5분 안이면 "쓰는 중"
constexpr int kMaxInputDewPerMin = 6;      // [R4] 분당 인정 입력 300번
constexpr int kSoftCapDew = 800;           // [R4] 하루 입력 이슬 800개 넘으면
constexpr int kSoftCapInputsPerDew = 100;  //      100번마다 1개
constexpr double kBonusPerMossling = 0.08; // 모스링 1마리당 +8% (더한다)
constexpr int kMaxMosslings = 12;
constexpr double kClickBonusCooldown = 2;  // 이슬 직접 클릭 +1, 2초 쿨다운

// 가격
int64_t price_expand(int bought);  // floor(25 × 1.35^n), 최대 16번
int64_t price_adopt(int bought);   // floor(60 × 1.55^n)
constexpr int kMaxExpand = 16;
constexpr int kMaxAdopt = kMaxMosslings - 1; // 처음 1마리 + 입양 11마리 = 12마리
constexpr int kGardenStartW = 64;            // 처음 이끼 폭
constexpr int kGardenStep = 16;              // 넓히기 1회 = +16px
constexpr int kGardenMaxW = kGardenStartW + kMaxExpand * kGardenStep; // 320

// 장식 8종 — 고정 가격 (기획안 5.3): 버섯·조약돌·등불·웅덩이·고사리·의자·풍차·온실
constexpr int kDecorCount = 8;
int64_t price_decor(int kind);     // kind 0~7, 범위 밖이면 -1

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
};

// 입력 n번이 들어왔다. now = 초, dayKey = 날짜. 반환: 새로 생긴 "기본" 이슬 방울 수 (화면에 떨어뜨릴 개수)
int on_inputs(State& s, int n, double now, int dayKey, int mosslings);

// 시간이 dt 초 흘렀다. 쓰는 중이면 90초마다 1방울. 반환: 새 방울 수
int on_time(State& s, double dt, double now, int mosslings);

// 이슬을 직접 클릭. 쿨다운이 지났으면 +1 하고 true
bool on_click_dew(State& s, double now);
} // namespace econ
