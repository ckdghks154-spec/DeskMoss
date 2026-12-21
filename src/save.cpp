#include "save.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <ctime>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>

namespace DeskMoss {

std::string SaveSystem::GetSaveDirectory() {
    char path[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, path))) {
        std::string dir = std::string(path) + "\\DeskMoss";
        CreateDirectoryA(dir.c_str(), NULL);
        return dir;
    }
    return ".";
}

std::string SaveSystem::GetSaveFilePath() {
    return GetSaveDirectory() + "\\save.json";
}

bool SaveSystem::SaveGame(const GameData& data) {
    std::string dir = GetSaveDirectory();
    std::string path = GetSaveFilePath();
    std::string tmpPath = path + ".tmp";
    std::string bakPath = path + ".bak";

    nlohmann::json j;
    j["version"] = data.version;
    j["dewCount"] = data.dewCount;
    j["totalDewCollected"] = data.totalDewCollected;
    j["totalInputs"] = data.totalInputs;
    j["gardenExpansions"] = data.gardenExpansions;
    j["mosslingCount"] = data.mosslingCount;
    j["decorations"] = data.decorations;
    j["windowScale"] = data.windowScale;
    j["topmost"] = data.topmost;
    j["soundEnabled"] = data.soundEnabled;
    j["runAtStartup"] = data.runAtStartup;
    j["achievementsFlags"] = data.achievementsFlags;

    // Write to tmp
    {
        std::ofstream file(tmpPath);
        if (!file.is_open()) return false;
        file << j.dump(4);
    }

    // Backup existing
    if (GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
        CopyFileA(path.c_str(), bakPath.c_str(), FALSE);
    }

    // Atomic move
    BOOL result = MoveFileExA(tmpPath.c_str(), path.c_str(),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    return result != FALSE;
}

bool SaveSystem::LoadGame(GameData& outData) {
    std::string path = GetSaveFilePath();
    std::string bakPath = path + ".bak";

    auto tryParse = [](const std::string& filePath, GameData& data) -> bool {
        std::ifstream file(filePath);
        if (!file.is_open()) return false;
        try {
            nlohmann::json j;
            file >> j;
            data.version = j.value("version", 1);
            data.dewCount = j.value("dewCount", 0LL);
            data.totalDewCollected = j.value("totalDewCollected", 0LL);
            data.totalInputs = j.value("totalInputs", 0LL);
            data.gardenExpansions = j.value("gardenExpansions", 0);
            data.mosslingCount = j.value("mosslingCount", 1);
            if (j.contains("decorations") && j["decorations"].is_array()) {
                data.decorations = j["decorations"].get<std::vector<std::string>>();
            }
            data.windowScale = j.value("windowScale", 3);
            data.topmost = j.value("topmost", true);
            data.soundEnabled = j.value("soundEnabled", false);
            data.runAtStartup = j.value("runAtStartup", false);
            data.achievementsFlags = j.value("achievementsFlags", 0);

            // Validation & clamping
            if (data.dewCount < 0) data.dewCount = 0;
            if (data.gardenExpansions < 0) data.gardenExpansions = 0;
            if (data.gardenExpansions > 16) data.gardenExpansions = 16;
            if (data.mosslingCount < 1) data.mosslingCount = 1;
            if (data.mosslingCount > 12) data.mosslingCount = 12;
            return true;
        } catch (...) {
            return false;
        }
    };

    if (tryParse(path, outData)) {
        return true;
    }

    // If main failed, try backup
    if (tryParse(bakPath, outData)) {
        // Preserve corrupted main file
        std::time_t t = std::time(nullptr);
        std::stringstream ss;
        ss << GetSaveDirectory() << "\\save.corrupt-" << t << ".json";
        MoveFileA(path.c_str(), ss.str().c_str());
        return true;
    }

    return false;
}

} // namespace DeskMoss
