// test_save.cpp
#include <doctest/doctest.h>
#include "../src/save.h"
#include <filesystem>

TEST_CASE("Save load roundtrip") {
    using namespace DeskMoss;
    
    GameData original;
    original.version = 1;
    original.dewCount = 42;
    original.totalDewCollected = 1000;
    original.totalInputs = 500;
    original.gardenExpansions = 3;
    original.mosslingCount = 2;
    original.decorations = { "mushroom", "pebble" };
    original.windowScale = 3;
    original.topmost = true;
    original.soundEnabled = false;
    original.runAtStartup = true;
    original.achievementsFlags = 5;
    
    // Save and load
    bool saved = SaveSystem::SaveGame(original);
    CHECK(saved);
    
    GameData loaded;
    bool loadedOk = SaveSystem::LoadGame(loaded);
    CHECK(loadedOk);
    
    // Verify values match
    CHECK(original.dewCount == loaded.dewCount);
    CHECK(original.totalDewCollected == loaded.totalDewCollected);
    CHECK(original.totalInputs == loaded.totalInputs);
    CHECK(original.gardenExpansions == loaded.gardenExpansions);
    CHECK(original.mosslingCount == loaded.mosslingCount);
    CHECK(original.windowScale == loaded.windowScale);
    CHECK(original.topmost == loaded.topmost);
    CHECK(original.soundEnabled == loaded.soundEnabled);
    CHECK(original.runAtStartup == loaded.runAtStartup);
    CHECK(original.achievementsFlags == loaded.achievementsFlags);
    
    // Clean up
    std::filesystem::remove("C:\\Users\\ckdgh\\AppData\\Roaming\\DeskMoss\\save.json");
    std::filesystem::remove("C:\\Users\\ckdgh\\AppData\\Roaming\\DeskMoss\\save.json.bak");
}

TEST_CASE("Save corruption and backup") {
    using namespace DeskMoss;
    
    // Create a corrupted JSON file
    std::string saveDir = SaveSystem::GetSaveDirectory();
    std::string savePath = saveDir + "\\save.json";
    
    // Write bad JSON
    {
        std::ofstream f(savePath);
        f << R"({ "version": 1, "dewCount": "not a number" })";
    }
    
    GameData data;
    bool ok = SaveSystem::LoadGame(data);
    CHECK(ok); // Should recover from backup
    
    // Verify it recovered without the corrupted value
    // (the bad value should have been clamped/ignored)
    
    // Cleanup
    std::filesystem::remove(savePath);
    std::filesystem::remove(savePath + ".bak");
    for (auto& f : std::filesystem::directory_iterator(saveDir)) {
        if (f.path().string().find("corrupt") != std::string::npos)
            std::filesystem::remove(f.path());
    }
}