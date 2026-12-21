#pragma once
#include <string>
#include <vector>

namespace DeskMoss {

struct GameData {
    int version = 1;
    long long dewCount = 0;
    long long totalDewCollected = 0;
    long long totalInputs = 0;
    int gardenExpansions = 0;
    int mosslingCount = 1;
    std::vector<std::string> decorations;
    int windowScale = 3;
    bool topmost = true;
    bool soundEnabled = false;
    bool runAtStartup = false;
    int achievementsFlags = 0;
};

class SaveSystem {
public:
    static std::string GetSaveDirectory();
    static std::string GetSaveFilePath();
    static bool SaveGame(const GameData& data);
    static bool LoadGame(GameData& outData);
};

} // namespace DeskMoss
