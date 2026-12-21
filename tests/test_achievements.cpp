// test_achievements.cpp
#include <doctest/doctest.h>
#include "../src/achievements.h"

TEST_CASE("Achievement checking") {
    using namespace DeskMoss;
    
    Achievements ach;
    
    // Initially none unlocked
    CHECK_FALSE(ach.IsAchieved("ACH_FIRST_DEW"));
    CHECK_FALSE(ach.IsAchieved("ACH_DEW_1K"));
    
    // Check reaching 1 dew
    ach.CheckAchievement("ACH_FIRST_DEW");
    CHECK(ach.IsAchieved("ACH_FIRST_DEW"));
    
    // Check reaching 1000 dews should unlock
    ach.CheckAchievement("ACH_DEW_1K");
    CHECK(ach.IsAchieved("ACH_DEW_1K"));
    
    // Same achievement shouldn't double-unlock (idempotent)
    ach.CheckAchievement("ACH_FIRST_DEW");
    CHECK(ach.IsAchieved("ACH_FIRST_DEW"));
    
    // Check garden expansion achievements
    for (int i = 1; i <= 7; ++i) {
        ach.CheckAchievement("ACH_GARDEN_HALF"); // This would normally be via check, but we test manually
    }
    CHECK(ach.IsAchieved("ACH_GARDEN_HALF"));
    
    // 16 expansions
    for (int i = 9; i <= 16; ++i) {
        ach.CheckAchievement("ACH_GARDEN_FULL");
    }
    CHECK(ach.IsAchieved("ACH_GARDEN_FULL"));
}

TEST_CASE("Achievement no duplicate unlocking") {
    using namespace DeskMoss;
    
    Achievements ach;
    
    // Unlock same achievement multiple times
    ach.Unlock("ACH_FIRST_DEW");
    ach.Unlock("ACH_FIRST_DEW");
    ach.Unlock("ACH_FIRST_DEW");
    
    // Should still be unlocked only once
    CHECK(ach.IsAchieved("ACH_FIRST_DEW"));
    CHECK_EQ(ach.GetUnlockedCount(), 1);
}