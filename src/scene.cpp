#include "scene.h"

#include "art.h"
#include "decor_fx.h"
#include "raylib.h"

void scene_draw(const World& world, long long dew, int tick, uint8_t* mask, const Garden* garden, const DecorFx* fx,
                int puddle, const Kit* kit, long long totalDew,
                const unsigned char* stars) {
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
    art::draw_dew_counter(dew);
}

int snapshot_run(const SnapshotArgs& a) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN | FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_UNDECORATED);
    InitWindow(art::W, art::H, "Desk Moss snapshot");
    if (!IsWindowReady()) return 2;

    art::init(a.garden, a.night);
    World world;
    world_init(world, a.mosslings, a.seed);
    long long dew = 1284;
    for (int t = 1; t <= a.ticks; ++t) {
        if (t % 9 == 0) world_add_drops(world, 1); // 화면 확인용으로 이슬을 고르게 떨어뜨림
        world_tick(world, a.sleep);
    }

    RenderTexture2D rt = LoadRenderTexture(art::W, art::H);
    BeginTextureMode(rt);
    ClearBackground(BLANK);
    scene_draw(world, dew, a.ticks, nullptr);
    EndTextureMode();

    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img); // RenderTexture 는 위아래가 뒤집혀 있음
    ImageResizeNN(&img, art::W * a.scale, art::H * a.scale);
    bool ok = ExportImage(img, a.path);
    UnloadImage(img);
    UnloadRenderTexture(rt);
    art::shutdown();
    CloseWindow();
    return ok ? 0 : 1;
}
