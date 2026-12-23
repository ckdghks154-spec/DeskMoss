#pragma once
// 정원 타일과 장식 배치, 구매 계산 — 순수 로직 (raylib·Win32 없음, 기획안 11장).
// tests/test_garden.cpp 가 검사한다. 화면 좌표 변환은 art::garden_x0() 를 쓰는 쪽(main·shop)이 맡는다.
#include <cstdint>

#include "econ.h"

constexpr int kCellW = 16;                          // 장식 칸 너비 (내부 픽셀)
constexpr int kMaxCells = econ::kGardenMaxW / kCellW; // 20칸

struct Garden {
    int boughtExpand = 0;               // 넓히기 산 횟수 (0~16)
    int boughtAdopt = 0;                // 입양 산 횟수 (0~11)
    uint8_t owned = 0;                  // 가진 장식 비트 (종류별 1개)
    int8_t placed[kMaxCells] = {};      // 칸 → 장식 번호, -1 이면 빈 칸
    bool lanternLit = true;             // 작은 등불 켜짐 (클릭으로 켜고 끈다)

    int width() const { return econ::kGardenStartW + boughtExpand * econ::kGardenStep; }
    int cells() const { return width() / kCellW; }
    bool has_decor(int kind) const { return kind >= 0 && kind < econ::kDecorCount && (owned & (1u << kind)) != 0; }
    bool is_placed(int kind) const {
        for (int c = 0; c < cells(); ++c)
            if (placed[c] == kind) return true;
        return false;
    }
};

// 장식 번호 (상점 순서): 효과는 정원에 놓여 있을 때만
enum Decor : int { kMushroom, kPebble, kLantern, kPuddle, kFern, kBench, kWindmill, kGreenhouse };
constexpr double kGreenhouseDiscount = 0.9; // 유리 온실: 넓히기·입양 10% 할인

// 놓인 장식으로 경제 효과를 만든다. night: 19~6시 (등불은 밤에 켜져 있을 때만)
// upg 를 주면 성장 업그레이드도 더한다 (econ::apply_upgrades)
econ::Perks garden_perks(const Garden& g, bool night, const int (*upg)[econ::kUpgCount] = nullptr);

enum class Buy : uint8_t { Ok, NoDew, Maxed, Owned, NoSpace, BadKind };

void garden_init(Garden& g);
int garden_decor_at(const Garden& g, int cell);    // 칸의 장식 번호, 없으면 -1
int garden_free_cell(const Garden& g);             // 첫 빈 칸, 없으면 -1
bool garden_can_place(const Garden& g, int decor, int cell);
bool garden_place(Garden& g, int decor, int cell); // 가진 장식을 빈 칸에 놓는다
int garden_pickup(Garden& g, int cell);            // 칸의 장식을 집는다(배치 해제). 없으면 -1
int garden_placed_count(const Garden& g);

int64_t garden_price_expand(const Garden& g);      // econ::price_expand(boughtExpand), 온실이 놓여 있으면 ×0.9
int64_t garden_price_adopt(const Garden& g);       // econ::price_adopt(boughtAdopt), 온실이 놓여 있으면 ×0.9

// 구매 — 성공하면 이슬을 빼고 상태를 바꾼다. 실패하면 아무것도 바꾸지 않는다
Buy garden_buy_expand(econ::State& s, Garden& g);
Buy garden_buy_adopt(econ::State& s, Garden& g);
Buy garden_buy_decor(econ::State& s, Garden& g, int kind); // 빈 칸이 있어야 산다
