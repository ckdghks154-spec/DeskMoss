#pragma once

// 업적 판정 — 순수 로직 (raylib·Win32·Steam 없음, 기획안 8장). tests/test_achievements.cpp 가 검사한다.
#include <cstdint>

#include "econ.h"
#include "garden.h"

// 저장 파일에 비트 위치로 저장되므로 순서 변경 금지, 뒤에만 추가
enum Ach {
    ACH_FIRST_DEW,
    ACH_DEW_1K,
    ACH_DEW_10K,
    ACH_GARDEN_HALF,
    ACH_GARDEN_FULL,
    ACH_FIRST_FRIEND,
    ACH_FULL_FAMILY,
    ACH_DECORATOR,
    ACH_NIGHT_OWL,
    ACH_PETTER,
    ACH_COUNT
};

constexpr int kNightOwlSec = 1800;
constexpr int kPetterCount = 100;
constexpr int kLanternKind = 2;

const char* ach_id(int a); // Steam 업적 API 이름, 범위 밖이면 ""
// 상태 → 이번에 새로 달성한 업적 비트 (achDone 에 있는 것은 빼고). 상태는 바꾸지 않는다
uint32_t ach_check(const econ::State& eco, const Garden& g);
// 밤에 등불이 놓여 있으면 dt 초를 nightSec 에 더한다 (여러 날에 걸쳐 쌓인다)
void ach_on_time(econ::State& eco, double dt, bool night, const Garden& g);
