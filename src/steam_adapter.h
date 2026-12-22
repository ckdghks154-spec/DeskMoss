#pragma once
// Steam 연동 (기획안 8장). -DSTEAM=ON 빌드에서만 Steamworks 를 부르고, 아니면 아무것도 안 한다.
// Steam 이 없거나 초기화에 실패해도 게임은 그대로 돈다. 업적 판정은 achievements(#27) 쪽, 여기는 전달만.
bool steam_init();                            // 성공하면 true
void steam_tick();                            // 콜백 처리 — 1초에 한 번
void steam_unlock(const char* achievementId); // 기획안 8장 ID (예: "ACH_FIRST_DEW"). 이미 달성이면 무시
void steam_shutdown();
