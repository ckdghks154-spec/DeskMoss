// 상점 연속 구매(꾹 누르기)와 뽑기 결과 기록 검사. 30FPS 로 누르고 있는 상황을 그대로 돌려 본다.
#include <cstdio>

#include "../src/art.h"
#include "../src/shop.h"
#include "../src/sound.h"

// shop_input.cpp 가 쓰는 그림·소리 함수는 빈 것으로 바꾼다
namespace art { int garden_x0() { return 256; } }
namespace sound { void play_pick() {} }

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

namespace {
struct Sim {
    ShopState s;
    econ::State eco;
    Garden g;
    Kit kit;
    double now = 10;
    int bags = 0;
    explicit Sim(long long dew) {
        garden_init(g);
        eco.dew = dew;
        s.open = true;
    }
    void frame(int item, bool pressed, bool down) { // main.cpp 와 같은 순서
        const int x = item < 0 ? -1 : shop_layout::kX0 + item * shop_layout::kItemW + 5, y = item < 0 ? -1 : 10;
        shop_update_hover(s, g, x, y);
        if (item >= 0) shop_input(s, eco, g, kit, x, y, pressed, down, now);
        bags += s.seedBags;
        s.seedBags = 0;
        now += 1.0 / 30;
    }
    void hold(int item, double sec) {
        frame(item, true, true);
        for (int i = 1; i < static_cast<int>(sec * 30); ++i) frame(item, false, true);
    }
};
} // namespace

int main() {
    { // 짧은 클릭은 하나만
        Sim t(100000);
        t.hold(0, 0.3);
        CHECK(t.g.boughtExpand == 1);
        t.frame(0, false, false);
        CHECK(t.s.hold.item == -1 && t.s.unsaved);
    }
    { // 꾹: 넓히기를 끝까지 사고 멈춘다
        Sim t(100000);
        t.hold(0, 5);
        CHECK(t.g.boughtExpand == econ::kMaxExpand);
        CHECK(t.s.hold.item == -1);
    }
    { // 이슬이 모자라면 멈추고 0 아래로 내려가지 않는다
        Sim t(100); // 12 + 16 + 22 + 31 = 81, 다음 43 은 못 산다
        t.hold(0, 3);
        CHECK(t.g.boughtExpand == 4 && t.eco.dew == 19);
        CHECK(t.s.hold.item == -1);
        t.eco.dew = 1000; // 멈춘 뒤에는 이슬이 생겨도 다시 누를 때까지 안 산다
        for (int i = 0; i < 30; ++i) t.frame(0, false, true);
        CHECK(t.g.boughtExpand == 4);
    }
    { // 입양을 다 하면 씨앗 주머니로 넘어가지 않고 멈춘다. 다시 누르면 씨앗을 계속 산다
        Sim t(1000000);
        t.hold(1, 6);
        CHECK(t.g.boughtAdopt == econ::kMaxAdopt && t.bags == 0);
        t.frame(1, false, false);
        t.hold(1, 3);
        CHECK(t.bags > 20 && t.bags < 50);
        const int before = t.bags;
        t.frame(1, false, false);
        for (int i = 0; i < 30; ++i) t.frame(1, false, false);
        CHECK(t.bags == before);
    }
    { // 누른 채 옆 칸이나 띠 밖으로 나갔다 돌아와도 이어서 사지 않는다
        Sim t(1000000);
        t.frame(0, true, true);
        t.frame(1, false, true);
        for (int i = 0; i < 60; ++i) t.frame(1, false, true);
        CHECK(t.g.boughtAdopt == 0 && t.g.boughtExpand == 1);
        for (int i = 0; i < 60; ++i) t.frame(0, false, true);
        CHECK(t.g.boughtExpand == 1);
        t.frame(0, true, true);
        t.frame(-1, false, true);
        for (int i = 0; i < 60; ++i) t.frame(0, false, true);
        CHECK(t.g.boughtExpand == 2);
    }
    { // 장식은 꾹 눌러도 하나만 사고 놓기로 넘어간다
        Sim t(100000);
        t.hold(2, 2);
        CHECK(t.g.has_decor(0) && !t.s.open && t.s.armedDecor == 0 && t.eco.dew == 100000 - 30);
    }
    { // 화면이 오래 멈췄다 돌아와도 한 번만
        Sim t(100000);
        t.frame(0, true, true);
        t.now += 10;
        t.frame(0, false, true);
        CHECK(t.g.boughtExpand == 2);
    }
    { // 결과 기록: 등급별 개수와 가장 높은 등급, 칸을 벗어나면 지워진다
        Sim t(0);
        t.frame(1, false, false);
        gacha::Result r;
        for (int sp : {3, gacha::kFirstLegend, gacha::kFirstRare, 5}) {
            r.species = sp;
            shop_note_draw(t.s, r);
        }
        CHECK(t.s.log.count == 4 && t.s.log.tiers[gacha::Common] == 2 && t.s.log.tiers[gacha::Rare] == 1);
        CHECK(t.s.log.best.species == gacha::kFirstLegend);
        t.frame(1, false, false);
        CHECK(t.s.log.count == 4);
        t.frame(0, false, false);
        CHECK(t.s.log.count == 0);
    }
    // ── 탭 (2026-12 경제 개편)
    auto clickTab = [](Sim& t, int tab) {
        const int x = shop_layout::kWalletX + tab * shop_layout::kTabStep + 4, y = shop_layout::kTabY + 5;
        CHECK(shop_layout::tab_at(x, y) == tab);
        shop_update_hover(t.s, t.g, x, y);
        shop_input(t.s, t.eco, t.g, t.kit, x, y, true, true, t.now);
        shop_input(t.s, t.eco, t.g, t.kit, x, y, false, false, t.now);
    };
    CHECK(shop_layout::tab_at(shop_layout::kWalletX + shop_layout::kTabW, shop_layout::kTabY + 5) == -1); // 탭 사이 틈
    CHECK(shop_layout::tab_at(5, shop_layout::kWalletY + 3) == -1);                                        // 가진 이슬 칸
    { // 성장: 꾹 누르면 최대 단계까지 사고 멈춘다
        Sim t(10000000);
        clickTab(t, shop_layout::kTabGrow);
        CHECK(t.s.tab == shop_layout::kTabGrow);
        t.hold(econ::kUpgHands, 6);
        CHECK(t.eco.upg[econ::kUpgHands] == econ::kUpgMax[econ::kUpgHands] && t.s.hold.item == -1);
        CHECK(t.g.boughtExpand == 0); // 정원 칸을 산 게 아니다
        t.hold(7, 0.3);               // 성장 탭엔 6번째 칸부터 품목이 없다
        CHECK(t.eco.dew == 10000000 - [] { long long n = 0; for (int l = 0; l < econ::kUpgMax[0]; ++l) n += econ::price_upgrade(0, l); return n; }());
    }
    { // 테마: 사면 바로 쓰고, 가진 것을 누르면 바꾼다
        Sim t(kThemePrice[2]);
        clickTab(t, shop_layout::kTabTheme);
        t.hold(2, 0.3);
        CHECK(kit_theme_owned(t.kit, 2) && t.kit.theme == 2 && t.eco.dew == 0);
        t.frame(-1, false, false);
        t.hold(0, 0.3);
        CHECK(t.kit.theme == 0 && t.eco.dew == 0);
        t.hold(5, 0.3); // 이슬 없음
        CHECK(!kit_theme_owned(t.kit, 5) && t.kit.theme == 0);
    }
    { // 액세서리: 사면 쓰고, 쓰던 걸 다시 누르면 벗는다 (꾹 눌러도 하나만)
        Sim t(100000);
        clickTab(t, shop_layout::kTabAcc);
        t.hold(4, 3);
        CHECK(kit_acc_owned(t.kit, 4) && kit_acc_owned_count(t.kit) == 1 && t.kit.accessory == 4);
        t.frame(-1, false, false);
        t.hold(4, 0.3);
        CHECK(t.kit.accessory == kAccNone && t.eco.dew == 100000 - kAccPrice[4]);
    }
    { // 살 게 있으면 불빛: 넓히기 값이 있으면 켜지고, 이슬이 없으면 꺼진다
        Sim t(0);
        CHECK(!shop_has_deal(t.eco, t.g));
        t.eco.dew = econ::price_expand(0);
        CHECK(shop_has_deal(t.eco, t.g));
    }
    std::printf("상점 연속 구매 검사: 통과 %d, 실패 %d\n", gPass, gFail);
    return gFail ? 1 : 0;
}
