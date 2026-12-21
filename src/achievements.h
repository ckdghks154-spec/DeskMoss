#pragma once
#include <string>
#include <vector>

namespace DeskMoss {

struct Achievement {
    std::string id;
    bool unlocked = false;
    std::string description;
};

class Achievements {
public:
    Achievements();

    void CheckAchievement(const std::string& id);
    bool IsAchieved(const std::string& id) const;
    void Unlock(const std::string& id);
    std::vector<Achievement> GetAllAchievements() const;
    int GetUnlockedCount() const;

private:
    std::vector<Achievement> m_achievements;
    bool HasReachedDewCount(long long count) const;
    bool HasReachedGardenExpansions(int count) const;
    bool HasMosslingCount(int count) const;
};

} // namespace DeskMoss
