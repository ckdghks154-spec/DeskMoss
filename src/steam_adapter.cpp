#include "steam_adapter.h"

#ifdef DM_STEAM
#include "steam/steam_api.h"

namespace {
bool gOn = false;
}

bool steam_init() { return gOn = SteamAPI_Init(); }

void steam_tick() {
    if (gOn) SteamAPI_RunCallbacks();
}

void steam_unlock(const char* id) {
    if (!gOn || !id || !SteamUserStats()) return;
    bool done = false;
    if (SteamUserStats()->GetAchievement(id, &done) && done) return;
    if (SteamUserStats()->SetAchievement(id)) SteamUserStats()->StoreStats();
}

void steam_shutdown() {
    if (gOn) SteamAPI_Shutdown();
    gOn = false;
}
#else
// shortcut: Steam 없는 빌드 — 모두 빈 동작. App ID·SDK 가 생기면 -DSTEAM=ON 으로 바꾼다
bool steam_init() { return false; }
void steam_tick() {}
void steam_unlock(const char*) {}
void steam_shutdown() {}
#endif
