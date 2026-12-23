#pragma once
// 그림 생성·캐시·그리기. 모든 텍스처는 처음 쓸 때 한 번 만들고 재사용한다 (기획안 2장 "매 프레임 할당 금지").
// 그리면서 CPU 클릭 마스크(320×48)에 불투명 픽셀을 찍는다 (선행조사 3-10).
#include <cstdint>

namespace art {
constexpr int W = 320;
constexpr int H = 48;
constexpr int kMossStyles = 12; // 모스링 생김새 가짓수 = 뽑기 일반 1~12번 (moss_styles.h)

enum Eyes { EYES_OPEN, EYES_BLINK, EYES_HAPPY, EYES_SLEEP };

struct MossLook {
    int v = 0;     // 생김새 0~11
    int sq = 0;    // -1 늘어남, 0 보통, 1 눌림
    int eyes = EYES_OPEN;
    int foot = 0;  // 0 두 발, 1 왼발 듦, 2 오른발 듦
    int sway = 0;  // 새싹 흔들림 0/1
    int look = 1;  // 눈동자 -1/0/1
    bool sprout = true; // 생김새의 머리 장식 (art_species.cpp 장식을 얹는 종류는 끈다)
};

enum Sprite {
    DEW, DEW_T, FERN, FLOWER, DAISY, MUSH, MUSH2, STONE, HEART, ZZ,
    TUFT_A, TUFT_B, CLOVER, PEBBLE, BUTTERCUP, FORGET, TULIP, LAVENDER, BFLY_A, BFLY_B, PLUS_ONE,
    SPRITE_COUNT
};

void init(int gardenWidth, bool night);
void shutdown();
void set_night(bool night);           // 바뀔 때만 다시 굽는다
void set_theme(int theme);            // 꾸미기 키트 색 테마 0~3 (kit.h). 바뀔 때만 다시 굽는다
void set_garden_width(int gardenWidth);
void set_garden_right_round(bool round); // 화면 끝에 안 붙었을 때 오른쪽 끝을 둥글게 닫는다 (기본 false = 오른쪽 잘림)
void grow_tick();                     // 성장 애니메이션 8Hz 로직 틱 (넓히기 직후에만 동작)

int garden_x0();                      // 정원 왼쪽 끝 (오른쪽에 붙어서 왼쪽으로 넓어진다)
int surface_y(int x);                 // 이끼 윗면 높이

// 그리기 — BeginTextureMode(320×48) 안에서 호출. mask 는 W*H 바이트
void begin_scene(uint8_t* mask);
void draw(Sprite s, int x, int y, bool flip = false);
void draw_on_ground(Sprite s, int x, int lift = 0, bool flip = false);
void draw_mossling(const MossLook& look, int x, int lift, bool flip);
void draw_props(int tick);                   // 바닥 소품 (정원 폭에 맞춰 자동 배치, 풀은 바람에 흔들림)
void draw_ambient(int tick);                 // 낮: 나비 / 밤: 반딧불이
void draw_number(long long n, int x, int y, bool dim = false); // 3×5 숫자, 글자 간격 4px. dim = 살 수 없는 값(붉은 색)
void draw_sparkle(int x, int y, int age);     // 줍기 반짝임: 0~3틱 동안 퍼지는 점 4개
void draw_new(int x, int y);
void draw_max(int x, int y);                 // 'MAX' 3글자 (폭 11px), draw_number 와 같은 모양
void draw_dew_counter(long long dew, long long stardust = 0, int x = -1); // x < 0 이면 정원 왼쪽 위
int mossling_size();                  // 모스링 칸 크기 (20)

// 꾸미기 키트 액세서리 0~5 (kit.h) — 모스링 머리 위. art_kit.cpp
void draw_accessory(int acc, int mossX, int lift, bool flip);
void accessories_unload();

// 모스링 종류 (gacha.h) — 일반은 머리 장식, 희귀 이상은 임시 표식. art_species.cpp
bool species_has_head(int species);
void draw_species_head(int species, int mossX, int lift, int sq, bool flip, int tick);
void species_unload();
// 희귀·전설·히든: 몸 전체가 다른 생물 (creature_sprites.h). 걷기 프레임·감은 눈·좌우 반전
bool creature_has(int species);
// tick: 전설 고유 동작(사슴 잎·고래 둥실·달토끼 깡충·불씨여우 불씨·고목 눈빛)과 밤의 반딧불 빛
void draw_creature(int species, int mossX, int lift, bool walkFrame, bool eyesClosed, bool flip, int tick);
void draw_growth(int stage, int mossX, bool flip); // 함께 자라기 1 새잎 · 2 꽃, 발밑 뒤쪽 (growth.h)
// 뽑기 연출 (world.h Reveal): age 0~5 씨앗 낙하, 6~11 등급 색으로 터짐. tier = gacha::Tier
void draw_reveal(int mossX, int age, int tier, int tick);
void draw_shine(int age, int tier);                     // 전설·히든: 정원을 가로지르는 빛
void draw_badge(bool isNew, int stars, int mossX, int lift); // 머리 위 NEW 또는 ★n
void draw_star_aura(int stars, int mossX, int lift, int tick); // ★2 가끔 반짝 · ★3 반짝임이 맴돈다
// 등급 오라 (gacha::Tier): 희귀 가끔 청록 반짝 · 전설 발밑 금빛 + 피어오르는 불티 + 머리 위 반짝 ·
// 히든 무지개 빛 점들이 몸 둘레를 돈다. back=true 는 몸 뒤(발밑 빛), false 는 몸 앞
void draw_tier_aura(int tier, int mossX, int lift, int tick, bool back);

// 상점·장식 (M4). 아이콘 순서 = 상점 품목 순서(넓히기·입양·장식 8종) + 버튼·체크·닫기
enum Icon {
    ICON_EXPAND, ICON_ADOPT, ICON_MUSH, ICON_PEBBLE, ICON_LANTERN, ICON_PUDDLE,
    ICON_FERN, ICON_BENCH, ICON_WINDMILL, ICON_GREENHOUSE,
    ICON_SHOP, ICON_CHECK, ICON_CLOSE, ICON_SEED,
    ICON_TAB_GARDEN, ICON_TAB_GROW, ICON_TAB_THEME, ICON_TAB_ACC, ICON_TAB_STAR, // 상점 탭 (shop.h). 별 = 별가루
    ICON_UPG_0, ICON_UPG_LAST = ICON_UPG_0 + 4,                    // 성장 업그레이드 5종 (econ::Upg 순서)
    ICON_DUST_0, ICON_DUST_LAST = ICON_DUST_0 + 4,                 // 별가루 품목 5종 (dust::Item 순서)
    ICON_COUNT
};
void draw_icon(Icon ic, int cx, int cy);            // 가운데 정렬, 클릭 마스크 포함
void draw_theme_swatch(int theme, int cx, int cy);  // 상점 '테마' 칸: 그 테마 색의 작은 이끼 언덕 (13×9)
void draw_accessory_icon(int acc, int cx, int cy);  // 상점 '액세서리' 칸: 액세서리 그림만 가운데에
void draw_sparkles(int tick);                       // 반짝이는 정원 (별가루): 정원 위 하늘에 반짝이는 별 몇 개
// 장식 0~7을 칸 가운데 땅 위에. 등불은 밤에 켜져 있으면(lit) 빛난다. lift·dx: 클릭 반응 흔들림
void draw_decor(int kind, int cellX, int tick, int lift = 0, int dx = 0, bool lit = true);
// 픽셀 판: 모서리를 1px 깎은 테두리 + 안쪽 아래 그늘 1줄 (클릭 마스크 포함, 밤·테마와 상관없는 색)
enum Plate { PLATE_PANEL, PLATE_COUNTER, PLATE_CELL, PLATE_CELL_OK, PLATE_CELL_NO, PLATE_BUTTON, PLATE_BUTTON_HOVER, PLATE_BAR, PLATE_COUNT };
void draw_plate(int x, int y, int w, int h, Plate kind);
void draw_placement_cursor(int cellX, int tick, bool ok); // 장식 놓을 칸 표시 (ok=놓을 수 있음)
} // namespace art
