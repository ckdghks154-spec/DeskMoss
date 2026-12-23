// 루프와 프레임 단계 전환. raylib 만 쓴다 — Win32 는 window_win32.cpp · input_counter.cpp 에서만 (기획안 3장 R3).
#include <algorithm>
#include <cstdint>
#include <utility>

#include "achievements.h"
#include "args.h"
#include "art.h"
#include "decor_fx.h"
#include "econ.h"
#include "garden.h"
#include "gacha.h"
#include "input_counter.h"
#include "petting.h"
#include "kit.h"
#include "raylib.h"
#include "save.h"
#include "scene.h"
#include "shop.h"
#include "sound.h"
#include "stardust.h"
#include "steam_adapter.h"
#include "strings.h"
#include "strip_window.h"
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

} // namespace

int main(int argc, char** argv) {
    Args args = ParseArgs(argc, argv);
    if (args.countTest > 0) return dm_input_selftest(args.countTest);
    if (args.snapshot) return snapshot_run(ToSnapshotArgs(args));

    // 저장 (M5). 개발용 인자로 띄운 실행은 진짜 세이브를 읽지도 쓰지도 않는다 (--demo 는 공짜 이슬)
    const bool devRun = args.dev;
    // 개발자 빌드는 다른 이름으로 하나만 — 진짜 게임과 같이 켜 둘 수 있다 (파일이 달라 서로 덮지 않는다)
    if (!devRun && !save_single_instance(kDevBuild ? L"Local\\DeskMoss.DevInstance" : L"Local\\DeskMoss.Instance")) return 0;
    SaveSlot gameSlot, setSlot;
    if (!devRun) {
        gameSlot = save_slot(kDevBuild ? L"save.dev.json" : L"save.json");
        setSlot = save_slot(kDevBuild ? L"settings.dev.json" : L"settings.local.json");
    }
    Settings cfg;
    slot_load_settings(setSlot, cfg);
    gScale = cfg.scale;
    bool topmost = cfg.topmost; // 항상 위 (기획안 4장, 메뉴에서 바꾼다)

    SetTraceLogLevel(LOG_WARNING);
    unsigned flags = FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_TOPMOST |
                     FLAG_WINDOW_UNFOCUSED | FLAG_WINDOW_MOUSE_PASSTHROUGH;
    if (args.hidden) flags |= FLAG_WINDOW_HIDDEN;
    SetConfigFlags(flags);
    InitWindow(art::W * gScale, art::H * gScale, "Desk Moss");
    SetExitKey(KEY_NULL); // raylib 기본값은 ESC 로 꺼진다 — 메뉴를 닫다가 게임이 꺼지지 않게
    void* hwnd = GetWindowHandle();
    StripDrag drag; // 띠 가로 위치 (기획안 4장 R4)
    drag.offset = cfg.stripX;
    if (!args.hidden) {
        dm_make_tool_window(hwnd);
        dm_desktop_start(hwnd); // 앞으로 불러오기 단축키 + 알림 영역 아이콘 (바탕화면 보기 대응은 strip_window)
        dm_move_window(hwnd, dm_strip_rect(art::W * gScale, art::H * gScale, &drag.offset), topmost);
    }
    dm_input_start(hwnd); // 실패해도 게임은 돈다 (기본 흐름 이슬만 생김)
    if (cfg.sound) sound::set_enabled(true);

    econ::State eco;
    Garden garden;
    garden_init(garden);
    MossState ms; // 꾸미기 키트(우클릭 메뉴 '꾸미기') · 뽑기 도감 (docs/design/mossling-gacha-growth.md) · 모스링 종류
    Kit& kit = ms.kit;
    gacha::Collection& dex = ms.dex;
    dex.rng = static_cast<uint32_t>(std::time(nullptr)) | 1u;
    if (slot_load_game(gameSlot, eco, garden, ms) == Load::Fresh) eco.dew = econ::kStartDew; // 없거나 깨졌으면 .bak, 둘 다 안 되면 새로 시작
    if (!steam_init()) TraceLog(LOG_INFO, "Steam 없이 실행"); // Steam 빌드가 아니거나 Steam 이 꺼져 있음
    auto announce = [](uint32_t bits) {
        for (int a = 0; a < ACH_COUNT; ++a)
            if (bits >> a & 1u) steam_unlock(ach_id(a));
    };
    if (!devRun && !kDevBuild) announce(eco.achDone); // Steam 이 꺼져 있을 때 달성한 것도 다시 알린다 (이미 된 것은 어댑터가 거른다)

    RenderTexture2D canvas = LoadRenderTexture(art::W, art::H);
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);
    RenderTexture2D worldRt = LoadRenderTexture(art::W, art::H); // 장면(반전 가능)과 UI 를 따로 그려 합친다
    SetTextureFilter(worldRt.texture, TEXTURE_FILTER_POINT);
    bool night = IsNightNow(args);
    art::init(devRun ? args.garden : garden.width(), night);
    art::set_theme(kit.theme);
    art::set_garden_right_round(dm_strip_attach(art::W * gScale, art::H * gScale, drag.offset) == STRIP_ATTACH_NONE);

    World world;
    world_init(world, args.mosslings + garden.boughtAdopt, static_cast<uint32_t>(std::time(nullptr)));
    for (const char* p = args.species; p && *p;) { // 개발용 --species=20,30,35
        const int sp = std::atoi(p);
        if (sp >= 0 && sp < gacha::kSpecies) world_receive(world, sp, true, true, 1);
        p = std::strchr(p, ',');
        if (p) ++p;
    }
    const int baseMoss = static_cast<int>(world.moss.size()) - garden.boughtAdopt; // 입양할 때마다 +1 (--species 로 더한 것 포함)
    for (size_t i = 0; i < world.moss.size(); ++i) {
        Mossling& m = world.moss[i];
        if (ms.species[i] >= 0) m.species = ms.species[i]; // 저장된 종류. 없으면 world_init 이 준 종류 그대로
        m.togetherSec = ms.togetherSec[i] + args.growHours * 3600; // 저장된 시간 + 개발용 --grow
        m.variant = gacha::moss_variant(m.species);
        if (!dex.stars[m.species]) dex.stars[m.species] = 1; // 정원에 있으면 도감에도 있다 (처음 모스링 = 새싹)
    }
    DecorFx fx; // 장식 클릭 반응
    ShopState shop;
    auto drawSeed = [&](bool adopt, int minTier = gacha::Common) { // 입양 · 씨앗 주머니 · 별가루 씨앗(minTier) 한 번
        gacha::Context ctx;
        ctx.hour = LocalNow().tm_hour;
        ctx.theme = kit.theme;
        ctx.dewAfter = eco.dew;
        ctx.allDecorPlaced = garden_placed_count(garden) == econ::kDecorCount;
        ctx.minTier = minTier;
        ctx.pity = dust::pity(eco); // 별가루 행운
        const gacha::Result r = gacha::roll(dex, ctx);
        eco.stardust += r.stardust; // 중복은 별가루
        world_receive(world, r.species, r.isNew, adopt, r.stars);
        shop_note_draw(shop, r);
    };
    Petting petting;
    shop_init(shop, dm_os_is_korean());
    double lastSave = GetTime();
    int saveFails = 0;
    bool quitting = false;
    auto saveGame = [&] { // 처음 실패하면 10초 뒤 다시, 계속 실패하면 1분마다 (교체 재시도가 0.5초 화면을 멈춘다)
        for (size_t i = 0; i < world.moss.size(); ++i) {
            ms.species[i] = static_cast<int8_t>(world.moss[i].species);
            ms.togetherSec[i] = static_cast<int>(world.moss[i].togetherSec);
        }
        saveFails = slot_store_game(gameSlot, eco, garden, ms) ? 0 : saveFails + 1;
        lastSave = GetTime() - (saveFails == 1 ? 50 : 0);
        if (saveFails == 2 && !devRun) dm_warn_save(dm_os_is_korean(), quitting); // 연속 실패마다 한 번만
    };
    if (!devRun && (gameSlot.path.empty() || !gameSlot.writable)) { // 이번 실행 내내 저장이 막혔다 → 바로 알린다
        dm_warn_save(dm_os_is_korean(), false);
        saveFails = 2;
    }

    dm_on_session_end([&] { saveGame(); }); // Windows 종료·로그오프: 60초를 기다리지 않고 바로 저장

    bool passthrough = true, hovering = false, resizeCursor = false;
    bool moveMode = false; // 우클릭 메뉴 '위치 조정': 띠 전체를 끌어 가로로 옮기고 '조정 종료' 버튼(좌클릭)으로 끝낸다
    auto finishMove = [&] { // 위치 조정 끝: 끄는 중이었으면 그 자리에서 저장
        if (drag.active) {
            strip_drag_end(drag);
            if (drag.offset != drag.startOffset) {
                cfg.stripX = drag.offset;
                slot_store_settings(setSlot, cfg);
            }
        }
        moveMode = false;
    };
    int bringSpecies = -1; // 도감에서 고른 종류 — 정원 모스링을 누르면 그 자리로
    int fps = kIdleFps;
    SetTargetFPS(fps);
    double acc = 0;
    int tick = 0;
    StripWindow strip;

    while (!WindowShouldClose()) {
        const bool paused = !args.hidden && strip_window_update(strip, hwnd, GetTime(), art::W * gScale, art::H * gScale, // 전체화면·잠김이면 쉰다 (기획안 2장)
                                                                drag, cfg.stripX, topmost);
        int attach = dm_strip_attach(art::W * gScale, art::H * gScale, drag.offset);
        bool mirror = attach == STRIP_ATTACH_LEFT; // 왼쪽 끝에 붙으면 장면을 좌우 반전해 그린다

        // 1) 클릭 통과: 커서 아래가 불투명할 때만 끈다. 상태가 바뀔 때만 호출
        int cx = 0, cy = 0;
        bool inside = !paused && dm_cursor_in_window(hwnd, &cx, &cy);
        const int ix = inside ? cx / gScale : -1, iy = inside ? cy / gScale : -1;
        int wx = mirror && ix >= 0 ? art::W - 1 - ix : ix; // 반전 렌더에서는 화면 x ↔ 장면 x
        const int uiX = (!shop.open && mirror && ix >= 0) ? ix + art::garden_x0() : ix; // 반전 중 닫힌 상점 버튼은 정원 오른쪽에 붙어 보인다
        shop_update_hover(shop, garden, uiX, iy);
        if (mirror && !shop.open && shop.armedDecor >= 0) { // 배치 대기 중 가리키는 칸은 반전된 장면 기준
            shop.hoverCell = -1;
            if (wx >= art::garden_x0() && wx < art::W) {
                const int c = (wx - art::garden_x0()) / kCellW;
                if (c >= 0 && c < garden.cells()) shop.hoverCell = c;
            }
        }
        const bool showShopButton = inside && !moveMode && !shop.open && shop.armedDecor < 0 && bringSpecies < 0; // 띠 위에 마우스를 올리면 보인다
        const bool doneHit = moveMode && inside && strip_move_done_at(ix, iy);
        const bool canGrab = !shop.open && shop.armedDecor < 0 && bringSpecies < 0 && !doneHit &&
                             strip_drag_grab_at(moveMode, inside, OpaqueAt(cx, cy), wx, art::garden_x0());
        bool wantPass = !drag.active && !(inside && (moveMode || OpaqueAt(cx, cy) ||
                                     (showShopButton && shop_layout::button_at(uiX, iy)) ||
                                     (shop.armedDecor >= 0 && shop.hoverCell >= 0)));
        if (wantPass != passthrough) {
            if (wantPass) SetWindowState(FLAG_WINDOW_MOUSE_PASSTHROUGH);
            else ClearWindowState(FLAG_WINDOW_MOUSE_PASSTHROUGH);
            passthrough = wantPass;
        }
        hovering = inside || drag.active;
        const bool wantResize = canGrab || drag.active;
        if (wantResize != resizeCursor) SetMouseCursor((resizeCursor = wantResize) ? MOUSE_CURSOR_RESIZE_EW : MOUSE_CURSOR_DEFAULT);
        if (drag.active) {
            int sx = 0;
            if (paused || !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) { // 잠기면 버튼 뗀 신호가 안 온다
                strip_drag_end(drag);
                if (drag.offset != drag.startOffset) { // 누르기만 했으면 잘린 값으로 덮지 않는다
                    cfg.stripX = drag.offset;
                    slot_store_settings(setSlot, cfg);
                }
            } else if (dm_cursor_screen_x(&sx)) {
                const int before = drag.offset;
                strip_drag_update(drag, sx);
                DmRect r = dm_strip_rect(art::W * gScale, art::H * gScale, &drag.offset);
                if (drag.offset != before) dm_move_window(hwnd, r, topmost);
            }
        }
        // 끌어서 화면 끝에 착 붙었으면 그 프레임부터 반전·둥근 끝을 맞춘다
        attach = dm_strip_attach(art::W * gScale, art::H * gScale, drag.offset);
        mirror = attach == STRIP_ATTACH_LEFT;
        art::set_garden_right_round(attach == STRIP_ATTACH_NONE); // 화면 끝에 안 붙었으면 오른쪽 끝을 둥글게 닫는다
        wx = mirror && ix >= 0 ? art::W - 1 - ix : ix;
        int wantFps = hovering ? kHoverFps : (world_all_asleep(world) ? kAsleepFps : kIdleFps);
        if (wantFps != fps) SetTargetFPS(fps = wantFps);

        const bool trayMenu = dm_take_tray_menu(); // 알림 영역 아이콘 오른쪽 클릭 → 같은 메뉴
        if (std::exchange(strip.summoned, false)) for (int i = 0; i < static_cast<int>(world.moss.size()); ++i) world_pet(world, i);
        if (!passthrough || trayMenu) {
            const bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
            if (moveMode) {
                if (pressed && doneHit) { // '조정 종료' 버튼: 좌클릭으로 위치 조정을 끝낸다
                    finishMove();
                } else if (pressed && !drag.active && canGrab) { // 위치 조정 모드: 띠 안 아무 데나 잡고 가로로 끈다
                    int sx = 0;
                    if (dm_cursor_screen_x(&sx)) strip_drag_begin(drag, sx);
                }
            } else if (shop.open) {
                const int themeBefore = kit.theme;
                if (shop_input(shop, eco, garden, kit, ix, iy, pressed, IsMouseButtonDown(MOUSE_BUTTON_LEFT), GetTime())) {
                    art::set_garden_width(garden.width()); // 넓히기를 샀으면 이끼 바닥을 다시 굽는다
                    if (kit.theme != themeBefore) art::set_theme(kit.theme); // 테마를 사거나 바꿨다
                    while (static_cast<int>(world.moss.size()) < baseMoss + garden.boughtAdopt &&
                           static_cast<int>(world.moss.size()) < econ::kMaxMosslings)
                        drawSeed(true); // 입양했으면 뽑아서 1마리 추가
                    for (; shop.seedBags > 0; --shop.seedBags) drawSeed(false); // 씨앗 주머니
                    for (int t = 0; t < 2; ++t) for (; shop.dustSeeds[t] > 0; --shop.dustSeeds[t]) drawSeed(false, t ? gacha::Legend : gacha::Rare);
                }
            } else if (pressed) {
                if (bringSpecies >= 0) {
                    const int i = world_moss_at(world, wx, iy);
                    if (i >= 0) {
                        world_set_species(world, i, bringSpecies);
                        bringSpecies = -1;
                        saveGame();
                        sound::play_pick();
                    }
                } else if (shop.armedDecor >= 0) {
                    // 장식 배치: 가리키는 칸에 놓는다. 놓을 수 없는 칸이면 그대로 대기
                    if (shop.hoverCell >= 0 && garden_place(garden, shop.armedDecor, shop.hoverCell)) {
                        shop.armedDecor = -1;
                        sound::play_pick();
                        saveGame();
                    }
                } else if (canGrab) {
                    int sx = 0;
                    if (dm_cursor_screen_x(&sx)) strip_drag_begin(drag, sx); // 손잡이 → 가로 위치 옮기기
                } else if (showShopButton && shop_layout::button_at(uiX, iy)) {
                    shop.open = true; // 상점 버튼 → 패널
                } else {
                    // 이슬 직접 클릭: +1 (쿨다운 2초)
                    int i = world_dew_at(world, wx, iy);
                    const int decor = i < 0 ? decor_at(garden, wx, iy) : -1;
                    if (i >= 0) {
                        bool bonus = econ::on_click_dew(eco, GetTime(), perks_now(garden, night, eco, dex, &world));
                        world_pop_dew(world, i, bonus);
                        sound::play_pick();
                    } else if (decor >= 0 &&
                               decor_click(decor, eco, garden, world, fx, GetTime(), perks_now(garden, night, eco, dex, &world))) {
                        sound::play_pick(); // 장식 반응 (버섯 +1 · 등불 · 웅덩이 수확 · 의자 하트)
                    }
                }
            }
            // 우클릭: 위치 조정 중에는 아무것도 하지 않는다(끝내기는 '조정 종료' 버튼을 좌클릭).
            // 상점·배치 중이면 닫기/취소, 아니면 메뉴 (M4): 배율 · 위치 조정 · 항상 위 · 소리 · 시작 프로그램 · 종료
            if (moveMode) {
                if (trayMenu) finishMove(); // 알림 영역 메뉴를 열면 위치 조정을 끝낸다
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && (shop.open || shop.armedDecor >= 0 || bringSpecies >= 0)) {
                shop.open = false;
                shop.armedDecor = -1;
                bringSpecies = -1; // 데려오기 취소
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || trayMenu) {
                DmMenuState menu;
                menu.scale = gScale;
                menu.topmost = topmost;
                menu.sound = sound::enabled();
                menu.startup = dm_is_run_at_startup();
                menu.kit = kit;
                menu.stardust = eco.stardust;
                menu.bonusPct = static_cast<int>((perks_now(garden, night, eco, dex, &world).allMult - 1) * 100 + 0.5);
                menu.stars = dex.stars;
                const DmMenuCmd cmd = dm_show_context_menu(hwnd, menu);
                if (cmd == DM_MENU_QUIT) break;
                if (cmd == DM_MENU_MOVE) { // 위치 조정 모드: 띠 전체를 끌 수 있고 '조정 종료' 버튼(좌클릭)으로 끝낸다
                    shop.open = false;
                    shop.armedDecor = -1;
                    bringSpecies = -1;
                    moveMode = true;
                } else if (cmd == DM_MENU_SCALE_2 || cmd == DM_MENU_SCALE_3 || cmd == DM_MENU_SCALE_4) {
                    const int ns = cmd == DM_MENU_SCALE_2 ? 2 : (cmd == DM_MENU_SCALE_3 ? 3 : 4);
                    if (ns != gScale) {
                        gScale = ns;
                        dm_move_window(hwnd, dm_strip_rect(art::W * gScale, art::H * gScale, &drag.offset), topmost);
                        cfg.stripX = drag.offset;
                    }
                } else if (cmd == DM_MENU_TOPMOST) {
                    topmost = !topmost;
                    dm_set_topmost(hwnd, topmost);
                } else if (cmd == DM_MENU_SOUND) {
                    sound::set_enabled(!sound::enabled());
                } else if (cmd == DM_MENU_STARTUP) {
                    dm_set_run_at_startup(!dm_is_run_at_startup()); // 레지스트리가 기준이라 파일에 따로 안 남긴다
                } else if (cmd >= DM_MENU_THEME_0 && cmd < DM_MENU_THEME_0 + kThemeCount) {
                    kit.theme = cmd - DM_MENU_THEME_0; // 잠긴 항목은 메뉴에서 회색이라 고를 수 없다
                    art::set_theme(kit.theme);
                    saveGame();
                } else if (cmd >= DM_MENU_DEX_0 && cmd < DM_MENU_DEX_0 + gacha::kSpecies) {
                    bringSpecies = cmd - DM_MENU_DEX_0; // 이제 정원의 모스링을 누르면 바뀐다 (우클릭 취소)
                } else if (cmd >= DM_MENU_ACC_NONE && cmd <= DM_MENU_ACC_0 + kAccMixed) {
                    kit.accessory = cmd == DM_MENU_ACC_NONE ? kAccNone : cmd - DM_MENU_ACC_0;
                    saveGame();
                }
                if (cmd == DM_MENU_SCALE_2 || cmd == DM_MENU_SCALE_3 || cmd == DM_MENU_SCALE_4 || cmd == DM_MENU_TOPMOST ||
                    cmd == DM_MENU_SOUND) {
                    cfg.scale = gScale;
                    cfg.topmost = topmost;
                    cfg.sound = sound::enabled();
                    slot_store_settings(setSlot, cfg); // stripX 는 끌거나 배율을 바꿀 때만 — 작은 화면에서 잘린 값으로 덮지 않는다
                }
            }
        }

        if (shop.unsaved && shop.hold.item < 0) { // 구매 직후 저장 (기획안 7장). 꾹 누르는 동안은 떼거나 멈춘 뒤 한 번만
            shop.unsaved = false;
            saveGame();
        }

        // 쓰다듬기: 모스링 위에서 좌우로 움직이면 하트 (기획안 5.4). 상점·배치·데려오기 중엔 안 함, 겹쳐도 획이 안 끊기게 어느 모스링인지는 안 따짐
        const int petMoss =
            inside && !moveMode && !shop.open && shop.armedDecor < 0 && bringSpecies < 0 ? world_moss_at(world, wx, iy) : -1;
        world.gazeX = inside && !moveMode && !shop.open ? wx : -1;
        if (pet_update(petting, petMoss >= 0, wx, GetTime())) {
            world_pet(world, petMoss);
            ++eco.pets;
        }

        if (paused) {
            dm_sleep_ms(1000); // 그리지 않는 동안 로직은 1초에 한 번 몰아서 돈다
            acc = 1.0;
        } else {
            acc += GetFrameTime();
            if (acc > 1.0) acc = kTick; // 오래 멈췄다 돌아와도 몰아서 돌리지 않음
        }
        bool sleepy = args.sleep || dm_idle_seconds() > kSleepAfter;
        while (acc >= kTick) {
            acc -= kTick;
            ++tick;
            art::grow_tick();
            double now = GetTime();
            int n = (int)world.moss.size();
            const econ::Perks perks = perks_now(garden, night, eco, dex, &world); // 놓인 장식 효과
            int drops = econ::on_inputs(eco, dm_input_take(), now, DayKey(), n, perks);
            drops += econ::on_time(eco, kTick, now, n, perks);
            if (args.demo && tick % 16 == 0) { ++drops; ++eco.dew; }
#ifdef DM_DEV
            if (args.rich && eco.dew < 1000000) eco.dew = eco.totalDew = 9999999;
#endif
            if constexpr (kDevBuild) // 개발자 빌드: 이슬 늘 가득 (누적 통계는 그대로)
                if (!devRun && eco.dew < kDevDew) eco.dew = kDevDew, eco.stardust = kDevDew / 10; // 별가루도 가득
            world_add_drops(world, drops);
            const int picked = world_tick(world, sleepy);
            if (picked > 0 && !paused) sound::play_pick();
            decor_fx_tick(fx);
            if (args.gachaDemo && tick % 32 == 0) drawSeed(false);
            if (tick % 8 == 0) steam_tick();
            if (tick % 80 == 0) art::set_night(night = IsNightNow(args)); // 10초마다 시계 확인
            ach_on_time(eco, kTick, night && !args.force, garden); // --night 로 고정한 밤은 세지 않는다
            if (const uint32_t got = ach_check(eco, garden)) {
                eco.achDone |= got;
                if (!devRun && !kDevBuild) announce(got);
            }
        }
        if (GetTime() - lastSave >= 60) saveGame(); // 60초마다 — 강제 종료돼도 1분 안쪽만 잃는다

        if (paused) {
            PollInputEvents(); // EndDrawing 이 하던 창 메시지 처리만 한다
            continue;
        }
        // 장면은 따로 그린다 — 화면 왼쪽 끝에 붙으면 이 층만 좌우 반전한다 (UI·글자는 그대로)
        BeginTextureMode(worldRt);
        ClearBackground(BLANK);
        scene_draw(world, eco.dew, tick, gMask, &garden, &fx, eco.puddle, &kit, eco.totalDew, dex.stars, eco.stardust, false);
        if (kit.sparkle) art::draw_sparkles(tick); // 반짝이는 정원 (별가루)
        EndTextureMode();
        if (mirror) { // 클릭 마스크도 장면과 같이 좌우로 뒤집는다
            for (int y = 0; y < art::H; ++y) {
                uint8_t* row = gMask + y * art::W;
                for (int x = 0; x < art::W / 2; ++x) std::swap(row[x], row[art::W - 1 - x]);
            }
        }
        BeginTextureMode(canvas);
        ClearBackground(BLANK);
        if (!moveMode) art::draw_dew_counter(eco.dew, eco.stardust, mirror ? 2 : -1); // 반전 중에는 정원 왼쪽 위(화면 왼쪽)에 그대로 보인다
        if (!moveMode) { // 위치 조정 중에는 상점·배치·데려오기 표시를 잠시 감춘다
            const int btnDx = mirror ? -art::garden_x0() : 0; // 반전 중 닫힌 상점 버튼은 보이는 정원 오른쪽 끝에 둔다
            if (shop.open) shop_draw(shop, eco, garden, kit);
            else if (shop.armedDecor >= 0) {
                const int c = shop.hoverCell;
                if (c >= 0) {
                    const int cellX = art::garden_x0() + c * kCellW;
                    const int drawX = mirror ? art::W - cellX - kCellW : cellX;
                    art::draw_placement_cursor(drawX, tick, garden_can_place(garden, shop.armedDecor, c));
                }
            }
            else if (bringSpecies >= 0 && inside) { // 데려오기: 가리킨 모스링에 깜빡이는 칸
                const int i = world_moss_at(world, wx, iy);
                if (i >= 0) {
                    int cellX = world.moss[i].x + 2;
                    if (mirror) cellX = art::W - cellX - kCellW;
                    art::draw_placement_cursor(cellX, tick, true);
                }
            }
            else if (showShopButton) shop_draw_button(shop, btnDx);
            else if (!inside) shop_draw_nudge(eco, garden, tick, btnDx); // 살 수 있는 게 있으면 상점 자리에 작은 불빛
        }
        EndTextureMode();

        const bool doneHover = moveMode && inside && doneHit && !drag.active;
        BeginDrawing();
        ClearBackground(BLANK);
        // RenderTexture 는 위아래가 뒤집혀 있음. mirror 면 가로도 뒤집어 원본의 오른쪽 끝이 화면 왼쪽 끝에 닿는다
        const Rectangle worldSrc = mirror ? Rectangle{static_cast<float>(art::W), 0, -static_cast<float>(art::W), -static_cast<float>(art::H)}
                                         : Rectangle{0, 0, static_cast<float>(art::W), -static_cast<float>(art::H)};
        DrawTexturePro(worldRt.texture, worldSrc,
                       Rectangle{0, 0, static_cast<float>(art::W * gScale), static_cast<float>(art::H * gScale)},
                       Vector2{0, 0}, 0, WHITE);
        DrawTexturePro(canvas.texture, Rectangle{0, 0, art::W, -art::H},
                       Rectangle{0, 0, static_cast<float>(art::W * gScale), static_cast<float>(art::H * gScale)},
                       Vector2{0, 0}, 0, WHITE);
        if (moveMode) { // 위치 조정 모드 표시: 노란 테두리 + 좌클릭 '조정 종료' 버튼
            const int bw = art::W * gScale, bh = art::H * gScale, th = gScale;
            const Color border{255, 214, 102, 255};
            DrawRectangle(0, 0, bw, th, border);
            DrawRectangle(0, bh - th, bw, th, border);
            DrawRectangle(0, 0, th, bh, border);
            DrawRectangle(bw - th, 0, th, bh, border);
            shop_draw_move_done(doneHover, gScale);
        }
        shop_draw_text(shop, eco, kit, gScale);
        if constexpr (kDevBuild) DrawText(str::dev_label(), art::W * gScale - 64, 4, 10, Color{255, 120, 120, 220}); // 개발자 빌드 표시 (배포본엔 없음)
        EndDrawing();
    }
    dm_on_session_end(nullptr); // 아래에서 상태를 정리하므로 더 부르지 않게
    quitting = true;
    saveGame();
    if (saveFails > 0 && gameSlot.writable) { // 마지막 저장: 한 번 더 → 또 실패하면 경고 창 → 닫으면 한 번 더
        saveFails = 1;
        saveGame();
        if (saveFails > 0) saveGame();
    }
    dm_desktop_stop(hwnd);
    steam_shutdown();
    shop_shutdown();
    art::accessories_unload();
    art::species_unload();
    art::shutdown();
    sound::shutdown();
    UnloadRenderTexture(worldRt);
    UnloadRenderTexture(canvas);
    CloseWindow();
    return 0;
}
