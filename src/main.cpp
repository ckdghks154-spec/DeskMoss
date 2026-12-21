#include "window_win32.h"
#include "input_counter.h"
#include "palette.h"
#include "sprites.h"
#include "strings.h"
#include "econ.h"
#include "garden.h"
#include "mossling.h"
#include "shop.h"
#include "save.h"
#include "achievements.h"
#include "steam_adapter.h"
#include <raylib.h>
#include <chrono>
#include <thread>

const int WINDOW_BASE_WIDTH = 320;
const int WINDOW_BASE_HEIGHT = 48;
const int DEFAULT_SCALE = 3; // 3x = 960x144 pixels

// Global systems
static InputCounter g_inputCounter;
static Garden g_garden;
static MosslingManager g_mosslings;
static ShopUI g_shop;
static Achievements g_achievements;
static SteamAdapter g_steam;

// State tracking
static int g_dewCountThisSession = 0;
static int g_dewCountSinceLastCheck = 0;
static int g_inputCountThisMinute = 0;
static int g_dewThisFrame = 0;
static int g_lastInputCount = 0;

static bool g_isSleepingThisFrame = false;

static RECT g_cursorLastSeen = { 0 };

// Dew drop particle struct
struct DewDrop {
    float x, y;
    float speedY;
    float life;
};

static std::vector<DewDrop> g_dewDrops;

void InitializeWindowStyles(HWND hwnd) {
    WindowWin32::SetupWindowStyles(hwnd);
    
    // Set transparent color key (Magenta for debug)
    SetLayeredWindowAttributes(hwnd, RGB(255, 0, 255), 0, LWA_COLORKEY);
    
    // Set initial mouse passthrough
    WindowWin32::ToggleMousePassthrough(hwnd, true);
}

void ProcessDewGeneration() {
    // Input-based generation (every 20 raw inputs = 1 dewy)
    g_inputCounter.Update();
    int currentInputCount = g_inputCounter.GetAndResetInputCount();
    int delta = currentInputCount - g_lastInputCount;
    
    if (delta > 0) {
        g_lastInputCount = currentInputCount;
        g_inputCountThisMinute += delta;
    }

    // Max 30 per minute
    if (g_inputCountThisMinute > EconomyConfig::MAX_DEW_PER_MINUTE_INPUT) {
        // No additional dews this frame if at cap
        return;
    }

    // Calculate how many more we can add
    int slots = EconomyConfig::MAX_DEW_PER_MINUTE_INPUT - g_inputCountThisMinute;
    int newDews = delta; // max we'd add

    for (int i = 0; i < newDews && i < slots; ++i) {
        g_dewDrops.push_back({ 
            static_cast<float>(rand() % static_cast<int>(Garden::GetWidth()) + 5),
            0.0f,
            30.0f + static_cast<float>(rand() % 20),
            1.0f
        });
        g_dewCountThisSession++;
        g_totalDewCollected++;
        g_dewThisFrame++;
        g_achievements.CheckAchievement("ACH_FIRST_DEW");
    }

    // Idle dew generation if user hasn't input for 5+ minutes
    static auto lastInputTime = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    auto idleSeconds = std::chrono::duration_cast<std::chrono::seconds>(now - lastInputTime).count();
    
    if (idleSeconds >= EconomyConfig::IDLE_TIMEOUT_MINUTES * 60) {
        if (g_inputCountThisMinute < EconomyConfig::MAX_DEW_PER_MINUTE_INPUT) {
            int idleDewCount = 1; // one every idle interval
            for (int i = 0; i < idleDewCount && g_inputCountThisMinute < EconomyConfig::MAX_DEW_PER_MINUTE_INPUT; ++i) {
                g_dewDrops.push_back({ 
                    static_cast<float>(rand() % static_cast<int>(Garden::GetWidth()) + 5),
                    0.0f,
                    30.0f + static_cast<float>(rand() % 20),
                    1.0f
                });
                g_dewCountThisSession++;
                g_totalDewCollected++;
                g_dewThisFrame++;
                g_achievements.CheckAchievement("ACH_FIRST_DEW");
            }
        }
        lastInputTime = now;
    }
}

void ProcessDewCollection() {
    // Simple: if cursor is on dewdrop area, remove and count
    // In practice, would check sprite collisions
    // For now, mouse click adds +1
    if (IsMousePressed(MOUSE_BUTTON_LEFT)) {
        // Check if clicked on dewdrops
        for (auto it = g_dewDrops.begin(); it != g_dewDrops.end(); ++it) {
            if (CheckCollisionPointRec(GetMousePosition(), { 0,0, 10,10 })) {
                g_dewDrops.erase(it);
                g_dewCountThisSession++;
                g_totalDewCollected++;
                g_achievements.CheckAchievement("ACH_FIRST_DEW");
                break; // only one per click
            }
        }
        // Small cooldown to avoid rapid fire
        // Actually, we just count once per frame
    }
}

void ProcessMosslings(float dt) {
    bool isSleeping = g_inputCounter.HasRecentInput(300); // 5 min = 300s
    
    // Update mosslings
    g_mosslings.Update(dt, isSleeping);
    g_isSleepingThisFrame = isSleeping;
}

void RenderSprites(int scale) {
    // Get current palette
    auto palette = DeskMoss::GetCurrentPalette();
    
    // Set the palette for raylib - each color index maps
    // We'll use raylib's Color mapping
    
    // Clear background with transparent
    BeginDrawing();
    ClearBackground(BLACK);
    
    // Draw garden background
    // ... (based on current width)
    
    // Draw mosslings
    auto mosslings = g_mosslings.GetMosslings();
    for (const auto& m : mosslings) {
        if (m.state == MosslingState::Sleeping) {
            // Draw sleep sprite
            DrawText("Zz", static_cast<int>(m.x), static_cast<int>(m.y), scale, WHITE);
        } else if (m.state == MosslingState::Walking) {
            // Alternate between walk frames
            // ...
            DrawRectangle(static_cast<int>(m.x), static_cast<int>(m.y), 8*scale, 8*scale, WHITE);
        }
    }
    
    // Draw dewdrops
    for (const auto& d : g_dewDrops) {
        DrawRectangle(static_cast<int>(d.x), static_cast<int>(d.y), 3*scale, 5*scale, WHITE);
    }
    
    // Draw garden border
    DrawRectangle(0, 0, Garden::GetWidth()*scale, scale*48, WHITE);
    
    // UI
    DrawText(("이슬: " + std::to_string(g_dewCountThisSession)).c_str(), 5, 5, scale*2, WHITE);
    
    // Shop button hint when mouse over garden area
    if (IsMousePositionInRect({ 0, 0, Garden::GetWidth()*scale, 48*scale })) {
        // Simple tooltip
    }
    
    EndDrawing();
}

void CheckMouseOverGarden() {
    // When mouse over garden area, show shop UI
    if (g_shop.IsOpen()) {
        // Could display shop
    }
    
    RECT gardenRect = { 0, 0, Garden::GetWidth()*DEFAULT_SCALE, 48*DEFAULT_SCALE };
    if (CheckCollisionPointRec(GetMousePosition(), gardenRect)) {
        // Show shop hint
    }
}

int main() {
    // Initialize raylib
    SetConfigFlags(FLAG_WINDOW_UNDECORATED | 
                   FLAG_WINDOW_TRANSPARENT | 
                   FLAG_WINDOW_TOPMOST | 
                   FLAG_WINDOW_MOUSE_PASSTHROUGH);
    
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    
    InitWindow(screenWidth, screenHeight, "Desk Moss");
    SetTargetFPS(8); // Base FPS
    
    // Get or set initial position
    WindowRect taskbar = WindowWin32::GetTaskbarRect();
    int windowX = screenWidth - WINDOW_BASE_WIDTH * DEFAULT_SCALE - 16;
    int windowY = taskbar.top;
    
    // Try to read saved position from save file
    GameData savedData;
    if (SaveSystem::LoadGame(savedData)) {
        windowX = savedData.windowScale > 0 ? 0 : screenWidth - WINDOW_BASE_WIDTH * savedData.windowScale - 16;
        windowY = savedData.topmost ? taskbar.top : screenHeight - 48 * DEFAULT_SCALE - 16;
    }
    
    // Set window position and size
    SetWindowSize(WINDOW_BASE_WIDTH * DEFAULT_SCALE, WINDOW_BASE_HEIGHT * DEFAULT_SCALE);
    SetWindowPosition(windowX, windowY);
    
    InitializeWindowStyles(GetWindowHandle());
    
    // Initialize systems
    g_inputCounter.Init(GetWindowHandle());
    g_steam.Initialize();
    
    // Load saved game state
    GameData currentData;
    if (!SaveSystem::LoadGame(currentData)) {
        // Fresh start
        currentData = GameData();
    }
    
    // Apply settings from save
    if (currentData.runAtStartup) {
        // Registry hack to set startup
        HKEY hKey;
        RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL);
        RegSetValueA(hKey, "DeskMoss", REG_SZ, "\"";
        // Simplified - would need full path
        RegCloseKey(hKey);
    }
    
    // Main loop
    auto lastTime = std::chrono::steady_clock::now();
    
    while (!WindowShouldClose()) {
        auto currentTime = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(currentTime - lastTime).count();
        lastTime = currentTime;
        
        // Update window position to always stay on top monitor
        WindowRect currentTaskbar = WindowWin32::GetTaskbarRect();
        SetWindowPosition(currentTaskbar.left + currentTaskbar.width - WINDOW_BASE_WIDTH * DEFAULT_SCALE - 16,
                         currentTaskbar.top);
        
        // Check fullscreen
        if (WindowWin32::IsFullscreenRunning()) {
            SetTargetFPS(1); // Just maintain window, not rendering
            continue;
        }
        
        // Update input tracking
        g_inputCounter.Update();
        
        // Process game logic
        ProcessDewGeneration();
        ProcessDewCollection();
        ProcessMosslings(dt);
        
        // Render
        RenderSprites(DEFAULT_SCALE);
        
        // Check mouse over garden for shop activation
        CheckMouseOverGarden();
    }
    
    // Save on exit
    GameData finalData;
    finalData.version = 1;
    finalData.dewCount = g_dewCountThisSession;
    finalData.totalDewCollected = g_totalDewCollected;
    finalData.totalInputs = g_inputCounter.GetAndResetInputCount();
    finalData.gardenExpansions = g_garden.GetExpansionCount();
    finalData.mosslingCount = g_mosslings.GetCount();
    finalData.decorations = g_garden.GetDecorations(); // simplified
    finalData.windowScale = DEFAULT_SCALE;
    finalData.topmost = true;
    finalData.soundEnabled = false;
    finalData.runAtStartup = true;
    finalData.achievementsFlags = g_achievements.GetUnlockedCount();
    
    SaveSystem::SaveGame(finalData);
    
    CloseWindow();
    return 0;
}
