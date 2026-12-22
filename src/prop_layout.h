#pragma once
// 바닥 소품 배치 (순수 로직, raylib 함수 호출 없음)
#include <vector>

#include "art.h"

namespace art {

struct PropSpot {
    Sprite kind;
    int x;
    bool sways;
};

int flower_density(int width);
int flower_unlock_width(Sprite kind);
int prop_width(Sprite kind); // 외곽선 포함
std::vector<PropSpot> layout_props(int x0);

} // namespace art
