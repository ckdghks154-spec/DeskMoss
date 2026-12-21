// 루프와 프레임 단계 전환. raylib 만 쓴다 — Win32 는 window_win32.cpp · input_counter.cpp 에서만 (기획안 3장 R3).
//
// 개발용 인자: --garden=N (정원 폭 64~320) --night / --day (낮밤 고정) --sleep (잠든 모습) --mosslings=N
//             --demo (2초마다 이슬 1방울 — 화면 확인용)
//             --snapshot=파일.png [--seed=N --ticks=N] (숨김 창으로 장면을 PNG 로 — 화면에 안 뜸)
//             --hidden (실제 루프를 숨김 창으로 — CPU 측정용, 화면에 안 뜸)
//             --count-test=초 (화면 없이 입력 횟수만 세서 %TEMP%\deskmoss-count.txt 에 기록)
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "art.h"
#include "econ.h"
#include "input_counter.h"
#include "raylib.h"
#include "scene.h"
#include "window_win32.h"
#include "world.h"

namespace {
constexpr int kScale = 3;          // 기본 배율 (우클릭 메뉴로 바꾸는 건 M4)
constexpr int kIdleFps = 8;        // 평상시
constexpr int kHoverFps = 30;      // 마우스가 띠 위에 있을 때
constexpr int kAsleepFps = 2;      // [R4] 모두 잠들고 마우스가 없을 때
constexpr double kTick = 1.0 / 8;  // 애니메이션·로직은 FPS 와 상관없이 8Hz
constexpr double kSleepAfter = 300; // 5분 무입력이면 잠

uint8_t gMask[art::W * art::H]; // 클릭 판정용 CPU 마스크

bool OpaqueAt(int wx, int wy) {
    int x = wx / kScale, y = wy / kScale;
    if (x < 0 || y < 0 || x >= art::W || y >= art::H) return false;
    return gMask[y * art::W + x] != 0;
}

struct Args {
    int garden = 64; // 기획안 5.3: 처음 64px
    int force = 0;   // 1 밤, -1 낮
    bool sleep = false;
    int mosslings = 1;
    int countTest = 0;
    bool demo = false;
    const char* snapshot = nullptr;
    uint32_t seed = 1;
    int ticks = 60;
    bool hidden = false;
};

Args ParseArgs(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        if (!std::strncmp(argv[i], "--garden=", 9)) a.garden = std::atoi(argv[i] + 9);
        else if (!std::strcmp(argv[i], "--night")) a.force = 1;
        else if (!std::strcmp(argv[i], "--day")) a.force = -1;
        else if (!std::strcmp(argv[i], "--sleep")) a.sleep = true;
        else if (!std::strncmp(argv[i], "--mosslings=", 12)) a.mosslings = std::atoi(argv[i] + 12);
        else if (!std::strcmp(argv[i], "--demo")) a.demo = true;
        else if (!std::strcmp(argv[i], "--hidden")) a.hidden = true;
        else if (!std::strncmp(argv[i], "--snapshot=", 11)) a.snapshot = argv[i] + 11;
        else if (!std::strncmp(argv[i], "--seed=", 7)) a.seed = static_cast<uint32_t>(std::atoi(argv[i] + 7));
        else if (!std::strncmp(argv[i], "--ticks=", 8)) a.ticks = std::atoi(argv[i] + 8);
        else if (!std::strncmp(argv[i], "--count-test=", 13)) a.countTest = std::atoi(argv[i] + 13);
    }
    if (a.garden < 64) a.garden = 64;
    if (a.garden > art::W) a.garden = art::W;
    if (a.mosslings < 1) a.mosslings = 1;
    if (a.mosslings > econ::kMaxMosslings) a.mosslings = econ::kMaxMosslings;
    return a;
}

std::tm LocalNow() {
    std::time_t t = std::time(nullptr);
    std::tm lt{};
    localtime_s(&lt, &t);
    return lt;
}

bool IsNightNow(const Args& a) {
    if (a.force) return a.force > 0;
    std::tm lt = LocalNow();
    return lt.tm_hour >= 19 || lt.tm_hour < 6; // 기획안 5.3
}

int DayKey() {
    std::tm lt = LocalNow();
    return (lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday;
}
} // namespace

int main(int argc, char** argv) {
    Args args = ParseArgs(argc, argv);
    if (args.countTest > 0) return dm_input_selftest(args.countTest);
    if (args.snapshot) {
        SnapshotArgs sa;
        sa.path = args.snapshot;
        sa.garden = args.garden;
        sa.mosslings = args.mosslings;
        sa.night = args.force > 0;
        sa.sleep = args.sleep;
        sa.ticks = args.ticks;
        sa.seed = args.seed;
        return snapshot_run(sa);
    }

    SetTraceLogLevel(LOG_WARNING);
    unsigned flags = FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_TOPMOST |
                     FLAG_WINDOW_UNFOCUSED | FLAG_WINDOW_MOUSE_PASSTHROUGH;
    if (args.hidden) flags |= FLAG_WINDOW_HIDDEN;
    SetConfigFlags(flags);
    InitWindow(art::W * kScale, art::H * kScale, "Desk Moss");
    void* hwnd = GetWindowHandle();
    if (!args.hidden) {
        dm_make_tool_window(hwnd);
        dm_move_window(hwnd, dm_strip_rect(art::W * kScale, art::H * kScale));
    }
    dm_input_start(hwnd); // 실패해도 게임은 돈다 (기본 흐름 이슬만 생김)

    RenderTexture2D canvas = LoadRenderTexture(art::W, art::H);
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);
    art::init(args.garden, IsNightNow(args));

    World world;
    world_init(world, args.mosslings, static_cast<uint32_t>(std::time(nullptr)));
    econ::State eco; // 저장·불러오기는 M5

    bool passthrough = true, hovering = false;
    int fps = kIdleFps;
    SetTargetFPS(fps);
    double acc = 0;
    int tick = 0;

    while (!WindowShouldClose()) {
        // 1) 클릭 통과: 커서 아래가 불투명할 때만 끈다. 상태가 바뀔 때만 호출
        int cx = 0, cy = 0;
        bool inside = dm_cursor_in_window(hwnd, &cx, &cy);
        bool wantPass = !(inside && OpaqueAt(cx, cy));
        if (wantPass != passthrough) {
            if (wantPass) SetWindowState(FLAG_WINDOW_MOUSE_PASSTHROUGH);
            else ClearWindowState(FLAG_WINDOW_MOUSE_PASSTHROUGH);
            passthrough = wantPass;
        }
        hovering = inside;
        int wantFps = hovering ? kHoverFps : (world_all_asleep(world) ? kAsleepFps : kIdleFps);
        if (wantFps != fps) SetTargetFPS(fps = wantFps);

        if (!passthrough) {
            // 이슬 직접 클릭: +1 (쿨다운 2초)
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                int i = world_dew_at(world, cx / kScale, cy / kScale);
                if (i >= 0) {
                    econ::on_click_dew(eco, GetTime());
                    world_pop_dew(world, i);
                }
            }
            // 임시 종료: 우클릭 (우클릭 메뉴는 M4)
            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) break;
        }

        // 2) 8Hz 로직: 입력 → 이슬 → 모스링
        acc += GetFrameTime();
        if (acc > 1.0) acc = kTick; // 오래 멈췄다 돌아와도 몰아서 돌리지 않음
        bool sleepy = args.sleep || dm_idle_seconds() > kSleepAfter;
        while (acc >= kTick) {
            acc -= kTick;
            ++tick;
            double now = GetTime();
            int n = (int)world.moss.size();
            int drops = econ::on_inputs(eco, dm_input_take(), now, DayKey(), n);
            drops += econ::on_time(eco, kTick, now, n);
            if (args.demo && tick % 16 == 0) { ++drops; ++eco.dew; }
            world_add_drops(world, drops);
            world_tick(world, sleepy);
            if (tick % 80 == 0) art::set_night(IsNightNow(args)); // 10초마다 시계 확인
        }

        // 3) 그리기 (320×48 → 정수배 확대)
        BeginTextureMode(canvas);
        ClearBackground(BLANK);
        scene_draw(world, eco.dew, tick, gMask);
        EndTextureMode();

        BeginDrawing();
        ClearBackground(BLANK);
        DrawTexturePro(canvas.texture, Rectangle{0, 0, art::W, -art::H}, // RenderTexture 는 위아래가 뒤집혀 있음
                       Rectangle{0, 0, art::W * kScale, art::H * kScale}, Vector2{0, 0}, 0, WHITE);
        EndDrawing();
    }
    art::shutdown();
    UnloadRenderTexture(canvas);
    CloseWindow();
    return 0;
}
