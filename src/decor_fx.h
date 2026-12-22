#pragma once
// 장식 클릭 반응 (기획안 5.3 확장, 2026-12-22 결정: "클릭 반응 + 놓으면 효과").
// 숫자 효과는 garden_perks()·econ 이 맡고, 여기서는 클릭 처리와 짧은 흔들림 연출만 한다.
#include "econ.h"
#include "garden.h"
#include "world.h"

constexpr int kDecorAnimTicks = 6; // 8Hz → 0.75초

struct DecorFx {
    int anim[econ::kDecorCount] = {}; // 남은 연출 틱
};

// 내부 좌표 (x, y) 아래 놓인 장식 번호, 없으면 -1. 땅 위(장식이 그려지는 곳)만 인정한다
int decor_at(const Garden& g, int x, int y);

// 장식 클릭. 반환: 소리를 낼 만한 반응이 있었나
//   버섯 +1(5분) · 조약돌 굴림 · 등불 켜기/끄기 · 웅덩이 수확 · 의자 하트 · 나머지 흔들림
bool decor_click(int kind, econ::State& eco, Garden& g, World& w, DecorFx& fx, double now,
                 const econ::Perks& p);

void decor_fx_tick(DecorFx& fx); // 8Hz

// 그릴 때 쓰는 오프셋: 통통 튀는 높이, 조약돌 구르기 가로 흔들림
int decor_fx_lift(const DecorFx& fx, int kind);
int decor_fx_dx(const DecorFx& fx, int kind);
