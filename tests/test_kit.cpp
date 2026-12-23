// 꾸미기 키트 검사: 이슬로 사기 · 옛 세이브 넘겨받기 · 액세서리 배정 (2026-12 경제 개편).
#include <cstdio>

#include "../src/kit.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

int main() {
    // 가격: 기본 테마만 공짜, 나머지는 오름차순 (상점에서 왼쪽부터 싸다)
    CHECK(kThemePrice[0] == 0);
    for (int i = 1; i < kAccCount; ++i) CHECK(kAccPrice[i] > kAccPrice[i - 1]);
    for (int i = 1; i < kThemeCount; ++i) CHECK(kThemePrice[i] > kThemePrice[i - 1]);

    // 처음: 기본 테마만, 액세서리 없음
    Kit k;
    CHECK(kit_theme_owned(k, 0) && !kit_theme_owned(k, 1) && !kit_theme_owned(k, -1) && !kit_theme_owned(k, kThemeCount));
    CHECK(kit_acc_owned_count(k) == 0 && kit_acc_for(k, 0) == kAccNone);

    // 사기: 이슬이 모자라면 아무것도 안 바뀐다
    int64_t dew = kThemePrice[1] - 1;
    CHECK(kit_buy_theme(k, dew, 1) == KitBuy::NoDew && dew == kThemePrice[1] - 1 && !kit_theme_owned(k, 1));
    dew = kThemePrice[1] + 5;
    CHECK(kit_buy_theme(k, dew, 1) == KitBuy::Ok && dew == 5 && kit_theme_owned(k, 1) && k.theme == 1); // 사면 바로 쓴다
    CHECK(kit_buy_theme(k, dew, 1) == KitBuy::Owned && dew == 5);
    CHECK(kit_buy_theme(k, dew, kThemeCount) == KitBuy::BadKind && kit_buy_acc(k, dew, -1) == KitBuy::BadKind);

    dew = 100000;
    CHECK(kit_buy_acc(k, dew, 2) == KitBuy::Ok && k.accessory == 2 && dew == 100000 - kAccPrice[2]);
    CHECK(kit_acc_for(k, 5) == 2);
    k.accessory = 3; // 안 가진 것을 고른 채면(옛 세이브 등) 안 씀
    CHECK(kit_acc_for(k, 0) == kAccNone);

    // 골고루: 가진 것만 돌아가며
    CHECK(kit_buy_acc(k, dew, 7) == KitBuy::Ok);
    k.accessory = kAccMixed;
    CHECK(kit_acc_for(k, 0) == 2 && kit_acc_for(k, 1) == 7 && kit_acc_for(k, 2) == 2);

    // 옛 세이브: 누적 이슬 해금 기준으로 열려 있던 것은 그대로 가진다
    Kit old;
    kit_grant_legacy(old, 1200);
    CHECK(kit_theme_owned(old, 0) && !kit_theme_owned(old, 1));
    CHECK(kit_acc_owned(old, 0) && kit_acc_owned(old, 1) && kit_acc_owned(old, 2) && !kit_acc_owned(old, 3));
    Kit rich;
    kit_grant_legacy(rich, 10000);
    CHECK(kit_theme_owned(rich, 3) && !kit_theme_owned(rich, 4) && kit_acc_owned(rich, 5) && !kit_acc_owned(rich, 6));


    std::printf("kit: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
