#pragma once
// 상점 UI (기획안 5.3, M4). 띠 위에 마우스를 올리면 오른쪽에 작은 상점 버튼이 생기고,
// 누르면 48px 띠 안에 품목 10종(넓히기·입양·장식 8종)이 아이콘 + 가격으로 펼쳐진다.
// 구매·배치 계산은 garden.cpp(순수 로직), 여기서는 그리기와 클릭 판정만 한다.
#include "econ.h"
#include "garden.h"

namespace shop_layout {
// 가로 320: 가진 이슬 3~43 | 품목 10칸 46~305 | 닫기 307~317.  세로 48: 칸 3~32 | 설명 줄 35~45
constexpr int kWalletX = 3, kWalletW = 41;
constexpr int kItemW = 26;      // 품목 칸 간격 (판은 25 + 틈 1)
constexpr int kX0 = 46;         // 첫 칸 왼쪽
constexpr int kCellY = 3;
constexpr int kCellH = 30;
constexpr int kBarY = 35, kBarH = 11;
constexpr int kCloseX = 307, kCloseS = 11;
constexpr int kButtonX = 300, kButtonY = 2, kButtonW = 17, kButtonH = 14; // 상점 버튼 (화면 끝에서 3px)
constexpr int kItems = 10;      // 0 넓히기, 1 입양, 2~9 장식 8종

// 패널 안 품목 번호, 없으면 -1
inline int item_at(int x, int y) {
    if (y < kCellY || y >= kCellY + kCellH) return -1;
    if (x < kX0 || x >= kX0 + kItemW * kItems) return -1;
    return (x - kX0) / kItemW;
}
inline bool close_at(int x, int y) { return x >= kCloseX - 1 && y >= 0 && y < kCellY + kCloseS + 2; } // 닫기 (조금 넉넉하게)
inline bool button_at(int x, int y) { // 우상단 상점 버튼
    return x >= kButtonX && x < kButtonX + kButtonW && y >= kButtonY && y < kButtonY + kButtonH;
}
} // namespace shop_layout

struct ShopState {
    bool open = false;
    int armedDecor = -1; // 배치 대기 중인 장식 번호 (-1 없음)
    int hoverItem = -1;  // 마우스가 올라간 품목 (-1 없음)
    int hoverCell = -1;  // 배치 대기 중 마우스가 가리키는 정원 칸 (-1 없음)
    bool hoverClose = false, hoverButton = false;
    bool seedMode = false; // 입양을 다 해서 입양 칸이 씨앗 주머니
    int seedBags = 0;      // 산 씨앗 주머니 — main 이 뽑기로 처리하고 0 으로
};

void shop_init(ShopState& s, bool korean);
void shop_shutdown();

// 상점 패널·버튼·배치 커서 — BeginTextureMode(320×48) 안에서 호출
void shop_draw_button(const ShopState& s);
void shop_draw(const ShopState& s, const econ::State& eco, const Garden& g);
void shop_draw_placement(const ShopState& s, const Garden& g, int tick);
// 아래 설명 줄의 글자 (OS 글꼴) — EndTextureMode 뒤 화면 좌표(창 픽셀)에서 호출
void shop_draw_text(const ShopState& s, int scale);

// 마우스 위치(내부 좌표)로 hover 갱신. 밖이면 x = -1
void shop_update_hover(ShopState& s, const Garden& g, int x, int y);

// 왼쪽 클릭 처리. 반환: true 면 클릭을 소비했다 (이슬 클릭으로 넘기지 않음)
bool shop_click(ShopState& s, econ::State& eco, Garden& g, int x, int y);
