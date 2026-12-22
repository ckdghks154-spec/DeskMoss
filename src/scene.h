#pragma once
// 한 프레임 그리기 — 실제 실행(main.cpp)과 오프스크린 스냅샷(snapshot.cpp)이 같은 코드를 쓴다.
#include <cstdint>

#include "garden.h"
#include "world.h"

// 320×48 RenderTexture 안에서 호출. mask 는 클릭 판정용 (nullptr 가능)
// garden 이 있으면 놓인 장식도 그린다 (스냅샷은 nullptr)
struct DecorFx;
struct Kit;
// fx: 장식 클릭 흔들림, puddle: 웅덩이에 고인 이슬 수 (있으면 웅덩이 위에 이슬이 맺혀 보인다)
void scene_draw(const World& world, long long dew, int tick, uint8_t* mask, const Garden* garden = nullptr,
                const DecorFx* fx = nullptr, int puddle = 0, const Kit* kit = nullptr, long long totalDew = 0,
                const unsigned char* stars = nullptr);

struct SnapshotArgs {
    const char* path = nullptr; // 쓸 PNG 경로
    int garden = 64;
    int mosslings = 1;
    bool night = false;
    bool sleep = false;
    int ticks = 60;             // 이만큼 시뮬레이션한 뒤의 장면
    uint32_t seed = 1;
    int scale = 3;
};

// 숨김 창으로 장면을 렌더해 PNG 로 쓴다. 화면에는 아무것도 뜨지 않는다. 성공하면 0
int snapshot_run(const SnapshotArgs& a);
