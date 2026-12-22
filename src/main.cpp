// 루프와 프레임 단계 전환. raylib 만 쓴다 — Win32 는 window_win32.cpp · input_counter.cpp 에서만 (기획안 3장 R3).
//
// 개발용 인자: --garden=N (정원 폭 64~320) --night / --day (낮밤 고정) --sleep (잠든 모습) --mosslings=N
//             --demo (2초마다 이슬 1방울 — 화면 확인용) --grow=시간 (함께 자라기 시작 시간, 5·20 이면 새잎·꽃)
//             --gacha-demo (4초마다 씨앗 주머니 1번 — 뽑기 연출 확인용, 이슬 안 씀)
//             --species=20,30,35 (그 종류를 --mosslings 위에 더해 등장 연출과 함께 — 희귀 이상 그림 확인용, 최대 12마리)
//             --snapshot=파일.png [--seed=N --ticks=N] (숨김 창으로 장면을 PNG 로 — 화면에 안 뜸)
//               + --species --grow --decor --theme=N --acc=N --shop --scale=N (상점 스크린샷용, tools/store-shots.ps1)
//             --hidden (실제 루프를 숨김 창으로 — CPU 측정용, 화면에 안 뜸)
//             --count-test=초 (화면 없이 입력 횟수만 세서 %TEMP%\deskmoss-count.txt 에 기록)
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "art.h"
#include "decor_fx.h"
#include "econ.h"
#include "garden.h"
#include "gacha.h"
#include "input_counter.h"
#include "kit.h"
#include "raylib.h"
#include "scene.h"
#include "shop.h"
#include "sound.h"
#include "steam_adapter.h"
#include "strip_drag.h"
#include "window_win32.h"
#include "world.h"

namespace {
int gScale = 3;                    // 기본 배율 — 우클릭 메뉴로 2·3·4배를 고른다 (M4)
constexpr int kIdleFps = 8;        // 평상시
constexpr int kHoverFps = 30;      // 마우스가 띠 위에 있을 때
constexpr int kAsleepFps = 2;      // [R4] 모두 잠들고 마우스가 없을 때
constexpr double kTick = 1.0 / 8;  // 애니메이션·로직은 FPS 와 상관없이 8Hz
constexpr double kSleepAfter = 300; // 5분 무입력이면 잠

uint8_t gMask[art::W * art::H]; // 클릭 판정용 CPU 마스크

bool OpaqueAt(int wx, int wy) {
    int x = wx / gScale, y = wy / gScale;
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
    double growHours = 0;
    bool gachaDemo = false;
    const char* species = nullptr;
    bool decor = false, shopShot = false; // 스냅샷 전용
    int theme = 0, acc = -1, scale = 3;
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
        else if (!std::strncmp(argv[i], "--grow=", 7)) a.growHours = std::atof(argv[i] + 7);
        else if (!std::strcmp(argv[i], "--gacha-demo")) a.gachaDemo = true;
        else if (!std::strncmp(argv[i], "--species=", 10)) a.species = argv[i] + 10;
        else if (!std::strncmp(argv[i], "--snapshot=", 11)) a.snapshot = argv[i] + 11;
        else if (!std::strncmp(argv[i], "--seed=", 7)) a.seed = static_cast<uint32_t>(std::atoi(argv[i] + 7));
        else if (!std::strncmp(argv[i], "--ticks=", 8)) a.ticks = std::atoi(argv[i] + 8);
        else if (!std::strncmp(argv[i], "--count-test=", 13)) a.countTest = std::atoi(argv[i] + 13);
        else if (!std::strcmp(argv[i], "--decor")) a.decor = true;
        else if (!std::strcmp(argv[i], "--shop")) a.shopShot = true;
        else if (!std::strncmp(argv[i], "--theme=", 8)) a.theme = std::atoi(argv[i] + 8);
        else if (!std::strncmp(argv[i], "--acc=", 6)) a.acc = std::atoi(argv[i] + 6);
        else if (!std::strncmp(argv[i], "--scale=", 8)) a.scale = std::atoi(argv[i] + 8);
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
        sa.species = args.species;
        sa.growHours = args.growHours;
        sa.decor = args.decor;
        sa.theme = args.theme >= 0 && args.theme < kThemeCount ? args.theme : 0;
        sa.accessory = args.acc >= kAccNone && args.acc <= kAccMixed ? args.acc : kAccNone;
        sa.shop = args.shopShot;
        sa.scale = args.scale >= 1 && args.scale <= 8 ? args.scale : 3;
        return snapshot_run(sa);
    }

    SetTraceLogLevel(LOG_WARNING);
    unsigned flags = FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_TOPMOST |
                     FLAG_WINDOW_UNFOCUSED | FLAG_WINDOW_MOUSE_PASSTHROUGH;
    if (args.hidden) flags |= FLAG_WINDOW_HIDDEN;
    SetConfigFlags(flags);
    InitWindow(art::W * gScale, art::H * gScale, "Desk Moss");
    void* hwnd = GetWindowHandle();
    StripDrag drag; // 띠 가로 위치 (기획안 4장 R4). 저장은 M5
    if (!args.hidden) {
        dm_make_tool_window(hwnd);
        dm_move_window(hwnd, dm_strip_rect(art::W * gScale, art::H * gScale, &drag.offset));
    }
    dm_input_start(hwnd); // 실패해도 게임은 돈다 (기본 흐름 이슬만 생김)
    if (!steam_init()) TraceLog(LOG_INFO, "Steam 없이 실행"); // Steam 빌드가 아니거나 Steam 이 꺼져 있음

    RenderTexture2D canvas = LoadRenderTexture(art::W, art::H);
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);
    bool night = IsNightNow(args);
    art::init(args.garden, night);

    World world;
    world_init(world, args.mosslings, static_cast<uint32_t>(std::time(nullptr)));
    for (Mossling& m : world.moss) m.togetherSec = args.growHours * 3600; // 개발용 --grow
    for (const char* p = args.species; p && *p;) { // 개발용 --species=20,30,35
        const int sp = std::atoi(p);
        if (sp >= 0 && sp < gacha::kSpecies) world_receive(world, sp, true, true, 1);
        p = std::strchr(p, ',');
        if (p) ++p;
    }
    econ::State eco; // 저장·불러오기는 M5
    Garden garden;   // 구매·장식 배치도 M5 에서 저장한다
    garden_init(garden);
    DecorFx fx; // 장식 클릭 반응
    Kit kit;    // 꾸미기 키트 — 우클릭 메뉴 '꾸미기'. 저장은 M5
    gacha::Collection dex; // 모스링 뽑기·도감 (docs/design/mossling-gacha-growth.md). 저장은 M5
    dex.rng = static_cast<uint32_t>(std::time(nullptr)) | 1u;
    for (const Mossling& m : world.moss) dex.stars[m.species] = 1; // 처음 모스링(새싹)
    auto drawSeed = [&](bool adopt) { // 입양 또는 씨앗 주머니 한 번
        gacha::Context ctx;
        ctx.hour = LocalNow().tm_hour;
        ctx.theme = kit.theme;
        ctx.dewAfter = eco.dew;
        ctx.allDecorPlaced = garden_placed_count(garden) == econ::kDecorCount;
        const gacha::Result r = gacha::roll(dex, ctx);
        eco.dew += r.refund; // ★3 뒤 중복은 이슬 환급
        eco.totalDew += r.refund;
        world_receive(world, r.species, r.isNew, adopt, r.stars);
    };
    ShopState shop;
    shop_init(shop, dm_os_is_korean());
    const int baseMoss = static_cast<int>(world.moss.size()); // 입양할 때마다 +1 (--species 로 더한 것 포함)

    bool passthrough = true, hovering = false, resizeCursor = false;
    int bringSpecies = -1; // 도감에서 고른 종류 — 정원 모스링을 누르면 그 자리로
    bool topmost = true; // 항상 위 (기획안 4장, 메뉴에서 바꾼다)
    int fps = kIdleFps;
    SetTargetFPS(fps);
    double acc = 0;
    int tick = 0;

    while (!WindowShouldClose()) {
        // 1) 클릭 통과: 커서 아래가 불투명할 때만 끈다. 상태가 바뀔 때만 호출
        int cx = 0, cy = 0;
        bool inside = dm_cursor_in_window(hwnd, &cx, &cy);
        const int ix = inside ? cx / gScale : -1, iy = inside ? cy / gScale : -1;
        shop_update_hover(shop, garden, ix, iy);
        const bool showShopButton = inside && !shop.open && shop.armedDecor < 0 && bringSpecies < 0; // 띠 위에 마우스를 올리면 보인다
        const bool onHandle = inside && !shop.open && shop.armedDecor < 0 && OpaqueAt(cx, cy) &&
                              strip_drag_handle_at(ix, art::garden_x0());
        bool wantPass = !drag.active && !(inside && (OpaqueAt(cx, cy) || (showShopButton && shop_layout::button_at(ix, iy)) ||
                                     (shop.armedDecor >= 0 && shop.hoverCell >= 0)));
        if (wantPass != passthrough) {
            if (wantPass) SetWindowState(FLAG_WINDOW_MOUSE_PASSTHROUGH);
            else ClearWindowState(FLAG_WINDOW_MOUSE_PASSTHROUGH);
            passthrough = wantPass;
        }
        hovering = inside || drag.active;
        const bool wantResize = onHandle || drag.active;
        if (wantResize != resizeCursor) SetMouseCursor((resizeCursor = wantResize) ? MOUSE_CURSOR_RESIZE_EW : MOUSE_CURSOR_DEFAULT);
        if (drag.active) {
            int sx = 0;
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                strip_drag_end(drag);
            } else if (dm_cursor_screen_x(&sx)) {
                const int before = drag.offset;
                strip_drag_update(drag, sx);
                DmRect r = dm_strip_rect(art::W * gScale, art::H * gScale, &drag.offset);
                if (drag.offset != before) dm_move_window(hwnd, r, topmost);
            }
        }
        int wantFps = hovering ? kHoverFps : (world_all_asleep(world) ? kAsleepFps : kIdleFps);
        if (wantFps != fps) SetTargetFPS(fps = wantFps);

        if (!passthrough) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (bringSpecies >= 0) {
                    const int i = world_moss_at(world, ix, iy);
                    if (i >= 0) {
                        world_set_species(world, i, bringSpecies);
                        bringSpecies = -1;
                        sound::play_pick();
                    }
                } else if (shop.armedDecor >= 0) {
                    // 장식 배치: 가리키는 칸에 놓는다. 놓을 수 없는 칸이면 그대로 대기
                    if (shop.hoverCell >= 0 && garden_place(garden, shop.armedDecor, shop.hoverCell)) {
                        shop.armedDecor = -1;
                        sound::play_pick();
                    }
                } else if (shop.open) {
                    shop_click(shop, eco, garden, ix, iy);
                    art::set_garden_width(garden.width()); // 넓히기를 샀으면 이끼 바닥을 다시 굽는다
                    while (static_cast<int>(world.moss.size()) < baseMoss + garden.boughtAdopt &&
                           static_cast<int>(world.moss.size()) < econ::kMaxMosslings)
                        drawSeed(true); // 입양했으면 뽑아서 1마리 추가
                    for (; shop.seedBags > 0; --shop.seedBags) drawSeed(false); // 씨앗 주머니
                } else if (onHandle) {
                    int sx = 0;
                    if (dm_cursor_screen_x(&sx)) strip_drag_begin(drag, sx); // 손잡이 → 가로 위치 옮기기
                } else if (showShopButton && shop_layout::button_at(ix, iy)) {
                    shop.open = true; // 상점 버튼 → 패널
                } else {
                    // 이슬 직접 클릭: +1 (쿨다운 2초)
                    int i = world_dew_at(world, ix, iy);
                    const int decor = i < 0 ? decor_at(garden, ix, iy) : -1;
                    if (i >= 0) {
                        econ::on_click_dew(eco, GetTime(), garden_perks(garden, night));
                        world_pop_dew(world, i);
                        sound::play_pick();
                    } else if (decor >= 0 &&
                               decor_click(decor, eco, garden, world, fx, GetTime(), garden_perks(garden, night))) {
                        sound::play_pick(); // 장식 반응 (버섯 +1 · 등불 · 웅덩이 수확 · 의자 하트)
                    }
                }
            }
            // 우클릭: 상점·배치 중이면 닫기/취소, 아니면 메뉴 (M4): 배율 · 항상 위 · 소리 · 시작 프로그램 · 종료
            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && (shop.open || shop.armedDecor >= 0 || bringSpecies >= 0)) {
                shop.open = false;
                shop.armedDecor = -1;
                bringSpecies = -1; // 데려오기 취소
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                DmMenuState ms;
                ms.scale = gScale;
                ms.topmost = topmost;
                ms.sound = sound::enabled();
                ms.startup = dm_is_run_at_startup();
                ms.theme = kit.theme;
                ms.accessory = kit.accessory;
                ms.totalDew = eco.totalDew;
                ms.stars = dex.stars;
                const DmMenuCmd cmd = dm_show_context_menu(hwnd, ms);
                if (cmd == DM_MENU_QUIT) break;
                if (cmd == DM_MENU_SCALE_2 || cmd == DM_MENU_SCALE_3 || cmd == DM_MENU_SCALE_4) {
                    const int ns = cmd == DM_MENU_SCALE_2 ? 2 : (cmd == DM_MENU_SCALE_3 ? 3 : 4);
                    if (ns != gScale) {
                        gScale = ns;
                        dm_move_window(hwnd, dm_strip_rect(art::W * gScale, art::H * gScale, &drag.offset), topmost);
                    }
                } else if (cmd == DM_MENU_TOPMOST) {
                    topmost = !topmost;
                    dm_set_topmost(hwnd, topmost);
                } else if (cmd == DM_MENU_SOUND) {
                    sound::set_enabled(!sound::enabled());
                } else if (cmd == DM_MENU_STARTUP) {
                    dm_set_run_at_startup(!dm_is_run_at_startup());
                } else if (cmd >= DM_MENU_THEME_0 && cmd < DM_MENU_THEME_0 + kThemeCount) {
                    kit.theme = cmd - DM_MENU_THEME_0; // 잠긴 항목은 메뉴에서 회색이라 고를 수 없다
                    art::set_theme(kit.theme);
                } else if (cmd >= DM_MENU_DEX_0 && cmd < DM_MENU_DEX_0 + gacha::kSpecies) {
                    bringSpecies = cmd - DM_MENU_DEX_0; // 이제 정원의 모스링을 누르면 바뀐다 (우클릭 취소)
                } else if (cmd >= DM_MENU_ACC_NONE && cmd <= DM_MENU_ACC_0 + kAccMixed) {
                    kit.accessory = cmd == DM_MENU_ACC_NONE ? kAccNone : cmd - DM_MENU_ACC_0;
                }
            }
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
            const econ::Perks perks = garden_perks(garden, night); // 놓인 장식 효과
            int drops = econ::on_inputs(eco, dm_input_take(), now, DayKey(), n, perks);
            drops += econ::on_time(eco, kTick, now, n, perks);
            if (args.demo && tick % 16 == 0) { ++drops; ++eco.dew; }
            world_add_drops(world, drops);
            if (world_tick(world, sleepy) > 0) sound::play_pick();
            decor_fx_tick(fx);
            if (args.gachaDemo && tick % 32 == 0) drawSeed(false);
            if (tick % 8 == 0) steam_tick();
            if (tick % 80 == 0) art::set_night(night = IsNightNow(args)); // 10초마다 시계 확인
        }

        // 3) 그리기 (320×48 → 정수배 확대)
        BeginTextureMode(canvas);
        ClearBackground(BLANK);
        scene_draw(world, eco.dew, tick, gMask, &garden, &fx, eco.puddle, &kit, eco.totalDew, dex.stars);
        if (shop.open) shop_draw(shop, eco, garden);
        else if (shop.armedDecor >= 0) shop_draw_placement(shop, garden, tick);
        else if (bringSpecies >= 0 && inside) { // 데려오기: 가리킨 모스링에 깜빡이는 칸
            const int i = world_moss_at(world, ix, iy);
            if (i >= 0) art::draw_placement_cursor(world.moss[i].x + 2, tick, true);
        }
        else if (showShopButton) shop_draw_button();
        EndTextureMode();

        BeginDrawing();
        ClearBackground(BLANK);
        DrawTexturePro(canvas.texture, Rectangle{0, 0, art::W, -art::H}, // RenderTexture 는 위아래가 뒤집혀 있음
                       Rectangle{0, 0, static_cast<float>(art::W * gScale), static_cast<float>(art::H * gScale)},
                       Vector2{0, 0}, 0, WHITE);
        if (shop.open) shop_draw_tooltip(shop, gScale, art::W * gScale, art::H * gScale);
        EndDrawing();
    }
    steam_shutdown();
    shop_shutdown();
    art::accessories_unload();
    art::species_unload();
    art::shutdown();
    sound::shutdown();
    UnloadRenderTexture(canvas);
    CloseWindow();
    return 0;
}
