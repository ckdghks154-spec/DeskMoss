#pragma once
#include <string>

namespace DeskMoss {

class SteamAdapter {
public:
    SteamAdapter();
    ~SteamAdapter();

    bool Initialize();
    void Shutdown();

    bool IsSteamRunning() const;
    void ReportAchievement(const std::string& id);

private:
    bool m_steamRunning;
};

} // namespace DeskMoss
