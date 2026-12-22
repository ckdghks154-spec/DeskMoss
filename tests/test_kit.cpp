// 꾸미기 키트 해금·액세서리 배정 검사.
#include <cstdio>

#include "../src/kit.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

int main() {
    // 테마: 기본은 처음부터, 나머지는 누적 이슬 경계에서 열림
    CHECK(kit_theme_unlocked(0, 0));
    CHECK(!kit_theme_unlocked(1, 1499) && kit_theme_unlocked(1, 1500));
    CHECK(!kit_theme_unlocked(3, 7999) && kit_theme_unlocked(3, 8000));
    CHECK(!kit_theme_unlocked(-1, 99999) && !kit_theme_unlocked(kThemeCount, 99999));

    // 해금 기준은 오름차순이어야 '골고루'가 앞에서부터 센다
    for (int i = 1; i < kAccCount; ++i) CHECK(kAccUnlock[i] > kAccUnlock[i - 1]);
    for (int i = 1; i < kThemeCount; ++i) CHECK(kThemeUnlock[i] > kThemeUnlock[i - 1]);

    // 하나 고르기: 잠겨 있으면 안 씀
    Kit k;
    CHECK(kit_acc_for(k, 0, 99999) == kAccNone);
    k.accessory = 2; // 꽃 핀 1200
    CHECK(kit_acc_for(k, 0, 1199) == kAccNone);
    CHECK(kit_acc_for(k, 5, 1200) == 2);

    // 골고루: 해금된 것만 돌아가며
    k.accessory = kAccMixed;
    CHECK(kit_acc_for(k, 0, 100) == kAccNone); // 아무것도 안 열림
    CHECK(kit_acc_for(k, 0, 600) == 0 && kit_acc_for(k, 1, 600) == 1 && kit_acc_for(k, 2, 600) == 0);
    CHECK(kit_acc_for(k, 11, 10000) == 11 % kAccCount);

    std::printf("kit: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
