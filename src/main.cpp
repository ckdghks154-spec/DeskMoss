// 루프와 프레임 단계 전환. raylib 만 쓴다 — Win32 는 window_win32.cpp 에서만 (기획안 3장 R3).
//
// 개발용 인자: --garden=N (정원 폭 64~320) --night / --day (낮밤 고정) --sleep (잠든 모습) --mosslings=N
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>

#include "art.h"
#include "mossling.h"
#include "raylib.h"
#include "window_win32.h"

namespace {
constexpr int kScale = 3;      // 기본 배율 (우클릭 메뉴로 바꾸는 건 M4)
constexpr int kIdleFps = 8;    // 평상시
constexpr int kHoverFps = 30;  // 마우스가 띠 위에 있을 때
constexpr double kTick = 1.0 / 8; // 애니메이션·로직은 FPS 와 상관없이 8Hz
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
};

Args ParseArgs(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        if (!std::strncmp(argv[i], "--garden=", 9)) a.garden = std::atoi(argv[i] + 9);
        else if (!std::strcmp(argv[i], "--night")) a.force = 1;
        else if (!std::strcmp(argv[i], "--day")) a.force = -1;
        else if (!std::strcmp(argv[i], "--sleep")) a.sleep = true;
        else if (!std::strncmp(argv[i], "--mosslings=", 12)) a.mosslings = std::atoi(argv[i] + 12);
    }
    if (a.garden < 64) a.garden = 64;
    if (a.garden > art::W) a.garden = art::W;
    if (a.mosslings < 1) a.mosslings = 1;
    if (a.mosslings > 12) a.mosslings = 12;
    return a;
}

bool IsNightNow(const Args& a) {
    if (a.force) return a.force > 0;
    std::time_t t = std::time(nullptr);
    std::tm lt{};
    localtime_s(&lt, &t);
    return lt.tm_hour >= 19 || lt.tm_hour < 6; // 기획안 5.3
}
} // namespace

int main(int argc, char** argv) {
    Args args = ParseArgs(argc, argv);
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_TOPMOST |
                   FLAG_WINDOW_UNFOCUSED | FLAG_WINDOW_MOUSE_PASSTHROUGH);
    InitWindow(art::W * kScale, art::H * kScale, "Desk Moss");
    void* hwnd = GetWindowHandle();
    dm_make_tool_window(hwnd);
    dm_move_window(hwnd, dm_strip_rect(art::W * kScale, art::H * kScale));

    RenderTexture2D canvas = LoadRenderTexture(art::W, art::H);
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);
    art::init(args.garden, IsNightNow(args));

    Rng rng{static_cast<uint32_t>(std::time(nullptr)) | 1u};
    std::vector<Mossling> moss(args.mosslings);
    for (size_t i = 0; i < moss.size(); ++i) {
        moss[i].variant = static_cast<int>(i % 4);
        moss[i].x = art::garden_x0() + 4 + static_cast<int>(i) * (args.garden - 26) / static_cast<int>(moss.size());
        moss[i].timer = rng.range(8, 24);
    }

    bool passthrough = true, hovering = false;
    SetTargetFPS(kIdleFps);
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
        if (inside != hovering) {
            hovering = inside;
            SetTargetFPS(hovering ? kHoverFps : kIdleFps);
        }
        // 임시 종료: 모스링이나 이끼를 우클릭 (우클릭 메뉴는 M4)
        if (!passthrough && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) break;

        // 2) 8Hz 로직
        acc += GetFrameTime();
        if (acc > 1.0) acc = kTick; // 오래 멈췄다 돌아와도 몰아서 돌리지 않음
        bool sleepy = args.sleep || dm_idle_seconds() > kSleepAfter;
        while (acc >= kTick) {
            acc -= kTick;
            ++tick;
            int minX = art::garden_x0() + 2, maxX = art::W - art::mossling_size() - 1;
            for (Mossling& m : moss) mossling_tick(m, minX, maxX, sleepy, rng);
            if (tick % 80 == 0) art::set_night(IsNightNow(args)); // 10초마다 시계 확인
        }

        // 3) 그리기 (320×48 → 정수배 확대)
        BeginTextureMode(canvas);
        ClearBackground(BLANK);
        art::begin_scene(gMask);
        int x0 = art::garden_x0();
        art::draw_on_ground(art::DAISY, x0 + 38);
        if (args.garden >= 120) art::draw_on_ground(art::FLOWER, x0 + 96);
        for (const Mossling& m : moss) {
            int lift = 0;
            art::MossLook look = mossling_look(m, tick, &lift);
            art::draw_mossling(look, m.x, lift, m.dir < 0);
            if (m.st == MState::Sleep)
                for (int k = 0; k < 3; ++k) {
                    int q = (m.zzPhase + k * 5) % 15;
                    if (q < 12) art::draw(art::ZZ, m.x + 14 + (q >> 2), art::surface_y(m.x + 10) - 18 - q);
                }
        }
        art::draw_fireflies(tick);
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
