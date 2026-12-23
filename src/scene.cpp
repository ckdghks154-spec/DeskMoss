#include "scene.h"

#include "art.h"
#include "decor_fx.h"
#include "gacha.h"
#include "kit.h"
#include "raylib.h"
#include "shop.h"

#include <cstdlib>
#include <cstring>

void scene_draw(const World& world, long long dew, int tick, uint8_t* mask, const Garden* garden, const DecorFx* fx,
                int puddle, const Kit* kit, long long totalDew,
                const unsigned char* stars, long long stardust, bool withCounter) {
    art::begin_scene(mask);
    art::draw_props(tick);
    if (garden) {
        int x0 = art::garden_x0();
        for (int c = 0; c < garden->cells(); ++c) {
            int d = garden_decor_at(*garden, c);
            if (d < 0) continue;
            const int cx = x0 + c * kCellW;
            art::draw_decor(d, cx, tick, fx ? decor_fx_lift(*fx, d) : 0, fx ? decor_fx_dx(*fx, d) : 0, garden->lanternLit);
            if (d == kPuddle && puddle > 0) art::draw(art::DEW, cx + 5, art::surface_y(cx + 8) - 12 - (tick / 4) % 2);
        }
    }
    world_draw(world, tick, kit, totalDew, stars);
    art::draw_ambient(tick);
    if (withCounter) art::draw_dew_counter(dew, stardust);
}

int snapshot_run(const SnapshotArgs& a) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN | FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_UNDECORATED);
    InitWindow(art::W, art::H, "Desk Moss snapshot");
    if (!IsWindowReady()) return 2;

    art::init(a.garden, a.night);
    World world;
    world_init(world, a.mosslings, a.seed);
    for (Mossling& m : world.moss) m.togetherSec = a.growHours * 3600;
    for (const char* p = a.species; p && *p;) { // 새로 얻은 종류처럼 교체 (등장 연출은 ticks 동안 끝난다)
        const int sp = std::atoi(p);
        if (sp >= 0 && sp < gacha::kSpecies) world_receive(world, sp, true, false, 1);
        p = std::strchr(p, ',');
        if (p) ++p;
    }
    Garden garden;
    garden_init(garden);
    garden.boughtExpand = (a.garden - econ::kGardenStartW) / econ::kGardenStep;
    if (garden.boughtExpand < 0) garden.boughtExpand = 0;
    if (a.decor) {
        garden.owned = 0xff;
        for (int d = 0; d < econ::kDecorCount; ++d) garden_place(garden, d, d * garden.cells() / econ::kDecorCount);
    }
    Kit kit{a.theme, a.accessory, (1u << kThemeCount) - 1, 0b0101010101u}; // 스냅샷: 테마는 다 가진 것으로, 액세서리는 절반
    kit.ownAccs |= a.accessory >= 0 && a.accessory < kAccCount ? 1u << a.accessory : 0u;
    art::set_theme(a.theme);
    econ::State eco;
    eco.dew = 1284;
    eco.upg[econ::kUpgHands] = 3;
    eco.stardust = 57;
    eco.blessing = 2;
    eco.upg[econ::kUpgFriends] = econ::kUpgMax[econ::kUpgFriends];
    long long dew = eco.dew;
    for (int t = 1; t <= a.ticks; ++t) {
        if (t % 9 == 0) world_add_drops(world, 1); // 화면 확인용으로 이슬을 고르게 떨어뜨림
        world_tick(world, a.sleep);
    }

    RenderTexture2D rt = LoadRenderTexture(art::W, art::H);
    BeginTextureMode(rt);
    ClearBackground(BLANK);
    scene_draw(world, dew, a.ticks, nullptr, &garden, nullptr, 0, &kit, 1000000, nullptr, eco.stardust);
    if (a.sparkle) art::draw_sparkles(a.ticks);
    ShopState shop;
    shop_init(shop, a.korean);
    shop.open = a.shop >= -1 && a.shop < 10;
    shop.tab = a.shopTab >= 0 && a.shopTab < shop_layout::kTabCount ? a.shopTab : 0;
    shop.hoverItem = shop.open ? a.shop : -1;
    gacha::Collection dex;
    dex.rng = a.seed;
    for (int i = 0; i < a.pulls; ++i) shop_note_draw(shop, gacha::roll(dex, gacha::Context{}));
    if (shop.open) shop_draw(shop, eco, garden, kit);
    else if (a.shop == 10) shop_draw_button(shop);
    EndTextureMode();

    // 실제 실행과 같은 순서: 정수배로 키운 뒤 설명 글자를 얹는다
    RenderTexture2D big = LoadRenderTexture(art::W * a.scale, art::H * a.scale);
    BeginTextureMode(big);
    ClearBackground(BLANK);
    DrawTexturePro(rt.texture, Rectangle{0, 0, art::W, -art::H},
                   Rectangle{0, 0, static_cast<float>(art::W * a.scale), static_cast<float>(art::H * a.scale)}, Vector2{0, 0}, 0, WHITE);
    shop_draw_text(shop, eco, kit, a.scale);
    EndTextureMode();
    Image img = LoadImageFromTexture(big.texture);
    ImageFlipVertical(&img); // RenderTexture 는 위아래가 뒤집혀 있음
    UnloadRenderTexture(big);
    bool ok = ExportImage(img, a.path);
    UnloadImage(img);
    UnloadRenderTexture(rt);
    shop_shutdown();
    art::accessories_unload();
    art::species_unload();
    art::shutdown();
    CloseWindow();
    return ok ? 0 : 1;
}
