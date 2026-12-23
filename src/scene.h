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
                const unsigned char* stars = nullptr, long long stardust = 0, bool withCounter = true);

struct SnapshotArgs {
    const char* path = nullptr; // 쓸 PNG 경로
    int garden = 64;
    int mosslings = 1;
    bool night = false;
    bool sleep = false;
    int ticks = 60;             // 이만큼 시뮬레이션한 뒤의 장면
    uint32_t seed = 1;
    int scale = 3;
    // 상점 스크린샷용 (tools/store-shots.ps1)
    const char* species = nullptr; // "20,30,35" — 처음 모스링을 그 종류로 바꾼다
    double growHours = 0;          // 함께 자란 시간 (5·20 이면 새잎·꽃)
    bool decor = false;            // 장식 8종을 고르게 놓는다
    int theme = 0;                 // 꾸미기 색 테마 0~7
    int accessory = -1;            // kAccNone(-1) · 0~9 · kAccMixed
    bool sparkle = false;         // 반짝이는 정원 (--sparkle)
    int shopTab = 0;              // 상점 탭 0 정원 · 1 성장 · 2 테마 · 3 액세서리 (--shop-tab=N)
    int shop = -2;                // -1 상점을 연 모습, 0~9 그 품목을 가리킴, 10 상점 버튼
    int pulls = 0;                // 상점에서 씨앗 주머니를 N번 뽑은 결과 줄
    bool korean = true;           // 설명 글자 언어
};

// 숨김 창으로 장면을 렌더해 PNG 로 쓴다. 화면에는 아무것도 뜨지 않는다. 성공하면 0
int snapshot_run(const SnapshotArgs& a);
