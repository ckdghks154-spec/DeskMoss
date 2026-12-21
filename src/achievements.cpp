#include "achievements.h"
#include <algorithm>

namespace DeskMoss {

Achievements::Achievements() {
    m_achievements = {
        { "ACH_FIRST_DEW", false, "이슬 처음 모음" },
        { "ACH_DEW_1K", false, "누적 이슬 1,000" },
        { "ACH_DEW_10K", false, "누적 이슬 10,000" },
        { "ACH_GARDEN_HALF", false, "정원 넓히기 8회" },
        { "ACH_GARDEN_FULL", false, "정원 넓히기 16회" },
        { "ACH_FIRST_FRIEND", false, "모스링 첫 입양" },
        { "ACH_FULL_FAMILY", false, "모스링 12마리" },
        { "ACH_DECORATOR", false, "장식 8종 전부" },
        { "ACH_NIGHT_OWL", false, "밤에 등불 켜진 상태 30분" },
        { "ACH_PETTER", false, "모스링 쓰다듬기 100회" },
    };
}

void Achievements::CheckAchievement(const std::string& id) {
    for (auto& ach : m_achievements) {
        if (ach.id == id) {
            if (!ach.unlocked) {
                ach.unlocked = true;
            }
            break;
        }
    }
}

bool Achievements::IsAchieved(const std::string& id) const {
    for (const auto& ach : m_achievements) {
        if (ach.id == id) {
            return ach.unlocked;
        }
    }
    return false;
}

void Achievements::Unlock(const std::string& id) {
    CheckAchievement(id);
}

std::vector<Achievement> Achievements::GetAllAchievements() const {
    return m_achievements;
}

int Achievements::GetUnlockedCount() const {
    int count = 0;
    for (const auto& ach : m_achievements) {
        if (ach.unlocked) count++;
    }
    return count;
}

bool Achievements::HasReachedDewCount(long long count) const {
    if (count >= 1000) CheckAchievement("ACH_DEW_1K");
    if (count >= 10000) CheckAchievement("ACH_DEW_10K");
    return count >= 1000;
}

bool Achievements::HasReachedGardenExpansions(int count) const {
    if (count >= 8) CheckAchievement("ACH_GARDEN_HALF");
    if (count >= 16) CheckAchievement("ACH_GARDEN_FULL");
    return count >= 8;
}

bool Achievements::HasMosslingCount(int count) const {
    if (count >= 1) CheckAchievement("ACH_FIRST_FRIEND");
    if (count >= 12) CheckAchievement("ACH_FULL_FAMILY");
    return count >= 1;
}

} // namespace DeskMoss
