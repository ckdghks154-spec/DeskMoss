#pragma once
// 함께 자라기 (docs/design/mossling-gacha-growth.md 4장): PC 를 같이 쓴 시간(모스링이 깨어 있는 시간)으로
// 모스링마다 단계가 오른다. 뽑기 운과 무관, 숫자 효과 없음 — 발밑 새잎(1단계) · 꽃(2단계)으로만 보인다.
constexpr double kGrowStage1Sec = 5 * 3600.0;  // 5시간
constexpr double kGrowStage2Sec = 20 * 3600.0; // 20시간

inline int growth_stage(double togetherSec) {
    return togetherSec >= kGrowStage2Sec ? 2 : (togetherSec >= kGrowStage1Sec ? 1 : 0);
}
