#pragma once
// 상점 UI (기획안 5.3, M4 → 2026-12 경제 개편). 띠 위에 마우스를 올리면 오른쪽에 작은 상점 버튼이 생기고,
// 누르면 48px 띠 안에 상점이 펼쳐진다. 왼쪽 탭 5개: 정원(넓히기·입양·장식 8종) · 성장(업그레이드 5종) ·
// 테마(색 8종) · 액세서리(10종) · 별가루(뽑기 중복으로 모은 두 번째 재화로 사는 것, stardust.h). 구매·배치 계산은 garden.cpp·econ.cpp·kit.h(순수 로직), 여기서는 그리기와 클릭 판정만.
#include "econ.h"
#include "gacha.h"
#include "garden.h"
#include "kit.h"
#include "shop_hold.h"
#include "stardust.h"

namespace shop_layout {
// 가로 320: 가진 이슬·탭 3~43 | 품목 10칸 46~305 | 닫기 307~317.  세로 48: 칸 3~32 | 설명 줄 35~45
constexpr int kWalletX = 3, kWalletW = 41;
constexpr int kWalletY = 3, kWalletH = 14;  // 가진 이슬 (아이콘 + 숫자 한 줄)
constexpr int kTabY = 19, kTabH = 14, kTabW = 7, kTabStep = 8; // 탭 5개: x 3·11·19·27·35
constexpr int kItemW = 26;      // 품목 칸 간격 (판은 25 + 틈 1)
constexpr int kX0 = 46;         // 첫 칸 왼쪽
constexpr int kCellY = 3;
constexpr int kCellH = 30;
constexpr int kBarY = 35, kBarH = 11;
constexpr int kCloseX = 307, kCloseS = 11;
constexpr int kButtonX = 300, kButtonY = 2, kButtonW = 17, kButtonH = 14; // 상점 버튼 (화면 끝에서 3px)
constexpr int kItems = 10;      // 칸 수 (가장 많은 탭 기준)

enum Tab : int { kTabGarden, kTabGrow, kTabTheme, kTabAcc, kTabStar, kTabCount };
// 탭마다 품목 수. 정원: 0 넓히기, 1 입양, 2~9 장식 8종 · 성장: 업그레이드 5종 · 테마 8 · 액세서리 10 · 별가루 5
inline constexpr int kTabItems[kTabCount] = {10, econ::kUpgCount, kThemeCount, kAccCount, dust::kItems};

// 패널 안 품목 칸 번호(탭 품목 수와 상관없이), 없으면 -1
inline int item_at(int x, int y) {
    if (y < kCellY || y >= kCellY + kCellH) return -1;
    if (x < kX0 || x >= kX0 + kItemW * kItems) return -1;
    return (x - kX0) / kItemW;
}
inline int tab_at(int x, int y) { // 왼쪽 탭 번호, 없으면 -1
    if (y < kTabY || y >= kTabY + kTabH || x < kWalletX) return -1;
    const int t = (x - kWalletX) / kTabStep;
    return (t < kTabCount && x - kWalletX - t * kTabStep < kTabW) ? t : -1;
}
inline bool close_at(int x, int y) { return x >= kCloseX - 1 && y >= 0 && y < kCellY + kCloseS + 2; } // 닫기 (조금 넉넉하게)
inline bool button_at(int x, int y) { // 우상단 상점 버튼
    return x >= kButtonX && x < kButtonX + kButtonW && y >= kButtonY && y < kButtonY + kButtonH;
}
} // namespace shop_layout

// 한 번 누르는 동안 뽑은 결과 — 패널이 정원을 덮어 연출이 안 보이므로 설명 줄에 등급과 이름을 보여 준다
struct DrawLog {
    int count = 0;
    int tiers[4] = {};   // 등급별 개수 (gacha::Tier)
    gacha::Result best;  // 가장 높은 등급 (같으면 마지막 것)
    int dust = 0;        // 이번에 모은 별가루
};

struct ShopState {
    bool open = false;
    int tab = shop_layout::kTabGarden; // 지금 보는 탭
    int hoverTab = -1;   // 마우스가 올라간 탭 (-1 없음)
    int armedDecor = -1; // 배치 대기 중인 장식 번호 (-1 없음)
    int hoverItem = -1;  // 마우스가 올라간 품목 (-1 없음)
    int hoverCell = -1;  // 배치 대기 중 마우스가 가리키는 정원 칸 (-1 없음)
    bool hoverClose = false, hoverButton = false;
    bool seedMode = false; // 입양을 다 해서 입양 칸이 씨앗 주머니
    int seedBags = 0;      // 산 씨앗 주머니 — main 이 뽑기로 처리하고 0 으로
    int dustSeeds[2] = {}; // 별가루로 산 희귀 씨앗 · 전설 씨앗 — 위와 같이 main 이 처리
    ShopHold hold;         // 꾹 눌러 연속 구매
    DrawLog log;
    bool unsaved = false;  // 샀는데 아직 저장 안 함 — main 이 연속 구매가 끝나면 저장하고 false 로
};

void shop_init(ShopState& s, bool korean);
void shop_shutdown();

// 상점 패널·버튼·배치 커서 — BeginTextureMode(320×48) 안에서 호출. dx: 버튼을 가로로 옮길 칸(반전 렌더에서 왼쪽 끝에 붙일 때)
void shop_draw_button(const ShopState& s, int dx = 0);
void shop_draw(const ShopState& s, const econ::State& eco, const Garden& g, const Kit& kit);
// 상점이 닫혀 있을 때: 살 수 있는 효과 품목(정원·성장)이 있으면 상점 버튼 자리에 작은 불빛이 깜빡인다
void shop_draw_nudge(const econ::State& eco, const Garden& g, int tick, int dx = 0);
bool shop_has_deal(const econ::State& eco, const Garden& g); // 위 불빛 조건 (테스트용)
void shop_draw_placement(const ShopState& s, const Garden& g, int tick);
// 아래 설명 줄의 글자 (OS 글꼴) — EndTextureMode 뒤 화면 좌표(창 픽셀)에서 호출
void shop_draw_text(const ShopState& s, const econ::State& eco, const Kit& kit, int scale);
// 위치 조정 모드 '조정 종료' 버튼 (화면 좌표, gScale 배율). 좌클릭으로만 끝낸다
void shop_draw_move_done(bool hover, int scale);

// 마우스 위치(내부 좌표)로 hover 갱신. 밖이면 x = -1
void shop_update_hover(ShopState& s, const Garden& g, int x, int y);

// 상점이 열려 있을 때 매 프레임. pressed: 왼쪽 버튼을 방금 눌렀다, down: 누르고 있다, now: 초
// 넓히기·입양·씨앗 주머니·업그레이드는 꾹 누르면 계속 산다 (이슬이 모자라거나 다 사면 멈춤). 뭔가 했으면 true
// 테마·액세서리: 안 가진 것은 사고 바로 쓰고, 가진 것은 누르면 쓴다(쓰던 액세서리는 벗는다)
bool shop_input(ShopState& s, econ::State& eco, Garden& g, Kit& kit, int x, int y, bool pressed, bool down, double now);
// 뽑은 결과를 설명 줄에 남긴다
void shop_note_draw(ShopState& s, const gacha::Result& r);
