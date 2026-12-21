#include "steam_adapter.h"
#include <windows.h>

namespace DeskMoss {

SteamAdapter::SteamAdapter() : m_steamRunning(false) {}

SteamAdapter::~SteamAdapter() {
    Shutdown();
}

bool SteamAdapter::Initialize() {
    // Steamworks initialization
    // If SDK not available, just return true without actual init
    // User config: -DSTEAM=ON enables actual SDK path
    // During dev with -DSTEAM=OFF, we just track state
    
    // Check if running from Steam
    char appidPath[MAX_PATH];
    snprintf(appidPath, MAX_PATH, "%s\\steam_appid.txt", "."); // relative, depends
    m_steamRunning = false; // placeholder
    
    // For dev builds without SDK, always return false but don't crash
    m_steamRunning = false;
    return true;
}

void SteamAdapter::Shutdown() {
}

bool SteamAdapter::IsSteamRunning() const {
    return m_steamRunning;
}

void SteamAdapter::ReportAchievement(const std::string& id) {
    // Thin adapter: would call SteamUserStats()->SetAchievement(id.c_str())
    // Then call SteamUserStats()->ForceAchievementReload()
    // If not running with Steam, just log/do nothing
}

} // namespace DeskMoss
