#pragma once
// 실행 인자 읽기와 시계 (main.cpp 전용).
//
// 개발용 인자: --garden=N (정원 폭 64~320) --night / --day (낮밤 고정) --sleep (잠든 모습) --mosslings=N
//             --demo (2초마다 이슬 1방울 — 화면 확인용) --grow=시간 (함께 자라기 시작 시간, 5·20 이면 새잎·꽃)
//             --rich (이슬이 떨어지지 않음, 저장 안 함) — 개발자 빌드 전용. 보통은 그냥 DeskMoss-dev.exe (tools\play_dev.bat):
//               이슬 가득 + save.dev.json 에 따로 저장. --demo · --gacha-demo 도 개발자 빌드 전용
//             --gacha-demo (4초마다 씨앗 주머니 1번 — 뽑기 연출 확인용, 이슬 안 씀)
//             --species=20,30,35 (그 종류를 --mosslings 위에 더해 등장 연출과 함께 — 희귀 이상 그림 확인용, 최대 12마리)
//             --snapshot=파일.png [--seed=N --ticks=N] (숨김 창으로 장면을 PNG 로 — 화면에 안 뜸)
//               + --species --grow --decor --theme=N --acc=N --shop[=N] --pulls=N --scale=N (상점 스크린샷용, tools/store-shots.ps1)
//             --hidden (실제 루프를 숨김 창으로 — CPU 측정용, 화면에 안 뜸)
//             --count-test=초 (화면 없이 입력 횟수만 세서 %TEMP%\deskmoss-count.txt 에 기록)
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "art.h"
#include "econ.h"
#include "kit.h"
#include "scene.h"

// 개발자 빌드 (cmake -DDESKMOSS_DEV=ON, build.bat dev → DeskMoss-dev.exe). 배포본(CI·릴리스)에는 이 기능이 아예 없다.
// 이슬이 늘 가득하고, 진짜 세이브 대신 save.dev.json 에 따로 저장한다 — 끄고 켜도 시험하던 상태가 이어진다.
#ifdef DM_DEV
constexpr bool kDevBuild = true;
#else
constexpr bool kDevBuild = false;
#endif
constexpr int64_t kDevDew = 9999999;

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
    bool dev = false; // 화면·낮밤·성장을 바꾸는 개발용 인자를 하나라도 줬다 → 진짜 세이브를 안 건드린다
    double growHours = 0;
    bool gachaDemo = false;
    bool rich = false, english = false;
    const char* species = nullptr;
    bool decor = false; // 스냅샷 전용
    int shopTab = 0;    // 스냅샷 전용: 상점 탭
    bool sparkle = false; // 스냅샷 전용: 반짝이는 정원
    int shopShot = -2;  // 스냅샷 전용: -1 상점 열림, 0~9 그 품목을 가리킴, 10 상점 버튼
    int pulls = 0;      // 스냅샷 전용: 씨앗 주머니를 N번 뽑은 결과 줄
    int theme = 0, acc = -1, scale = 3;
};

inline Args ParseArgs(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        if (!std::strncmp(argv[i], "--garden=", 9)) a.garden = std::atoi(argv[i] + 9);
        else if (!std::strcmp(argv[i], "--night")) a.force = 1;
        else if (!std::strcmp(argv[i], "--day")) a.force = -1;
        else if (!std::strcmp(argv[i], "--sleep")) a.sleep = true;
        else if (!std::strncmp(argv[i], "--mosslings=", 12)) a.mosslings = std::atoi(argv[i] + 12);
#ifdef DM_DEV // 공짜 이슬·뽑기는 개발자 빌드에만 (배포본은 인자를 줘도 무시)
        else if (!std::strcmp(argv[i], "--demo")) a.demo = true;
        else if (!std::strcmp(argv[i], "--gacha-demo")) a.gachaDemo = true;
        else if (!std::strcmp(argv[i], "--rich")) a.rich = true;
#endif
        else if (!std::strcmp(argv[i], "--hidden")) a.hidden = true;
        else if (!std::strncmp(argv[i], "--grow=", 7)) a.growHours = std::atof(argv[i] + 7);
        else if (!std::strncmp(argv[i], "--species=", 10)) a.species = argv[i] + 10;
        else if (!std::strncmp(argv[i], "--snapshot=", 11)) a.snapshot = argv[i] + 11;
        else if (!std::strncmp(argv[i], "--seed=", 7)) a.seed = static_cast<uint32_t>(std::atoi(argv[i] + 7));
        else if (!std::strncmp(argv[i], "--ticks=", 8)) a.ticks = std::atoi(argv[i] + 8);
        else if (!std::strncmp(argv[i], "--count-test=", 13)) a.countTest = std::atoi(argv[i] + 13);
        else if (!std::strcmp(argv[i], "--decor")) a.decor = true;
        else if (!std::strcmp(argv[i], "--shop")) a.shopShot = -1;
        else if (!std::strncmp(argv[i], "--shop=", 7)) a.shopShot = std::atoi(argv[i] + 7);
        else if (!std::strncmp(argv[i], "--pulls=", 8)) a.pulls = std::atoi(argv[i] + 8);
        else if (!std::strcmp(argv[i], "--en")) a.english = true; // 스냅샷 설명 글자를 영어로
        else if (!std::strncmp(argv[i], "--theme=", 8)) a.theme = std::atoi(argv[i] + 8);
        else if (!std::strncmp(argv[i], "--acc=", 6)) a.acc = std::atoi(argv[i] + 6);
        else if (!std::strncmp(argv[i], "--scale=", 8)) a.scale = std::atoi(argv[i] + 8);
        else if (!std::strncmp(argv[i], "--shop-tab=", 11)) a.shopTab = std::atoi(argv[i] + 11);
        else if (!std::strcmp(argv[i], "--sparkle")) a.sparkle = true;
    }
    for (int i = 1; i < argc; ++i)
        if (!std::strncmp(argv[i], "--garden=", 9) || !std::strncmp(argv[i], "--mosslings=", 12) ||
            !std::strcmp(argv[i], "--demo") || !std::strcmp(argv[i], "--rich") || !std::strcmp(argv[i], "--hidden") || !std::strcmp(argv[i], "--night") ||
            !std::strcmp(argv[i], "--day") || !std::strcmp(argv[i], "--sleep") ||
            !std::strncmp(argv[i], "--grow=", 7) || !std::strcmp(argv[i], "--gacha-demo") ||
            !std::strncmp(argv[i], "--species=", 10))
            a.dev = true;
    if (a.garden < 64) a.garden = 64;
    if (a.garden > art::W) a.garden = art::W;
    if (a.mosslings < 1) a.mosslings = 1;
    if (a.mosslings > econ::kMaxMosslings) a.mosslings = econ::kMaxMosslings;
    return a;
}

inline std::tm LocalNow() {
    std::time_t t = std::time(nullptr);
    std::tm lt{};
    localtime_s(&lt, &t);
    return lt;
}

inline bool IsNightNow(const Args& a) {
    if (a.force) return a.force > 0;
    std::tm lt = LocalNow();
    return lt.tm_hour >= 19 || lt.tm_hour < 6; // 기획안 5.3
}

inline int DayKey() {
    std::tm lt = LocalNow();
    return (lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday;
}

inline SnapshotArgs ToSnapshotArgs(const Args& a) {
    SnapshotArgs sa;
    sa.path = a.snapshot;
    sa.garden = a.garden;
    sa.mosslings = a.mosslings;
    sa.night = a.force > 0;
    sa.sleep = a.sleep;
    sa.ticks = a.ticks;
    sa.seed = a.seed;
    sa.species = a.species;
    sa.growHours = a.growHours;
    sa.decor = a.decor;
    sa.theme = a.theme >= 0 && a.theme < kThemeCount ? a.theme : 0;
    sa.accessory = a.acc >= kAccNone && a.acc <= kAccMixed ? a.acc : kAccNone;
    sa.shop = a.shopShot;
    sa.shopTab = a.shopTab;
    sa.sparkle = a.sparkle;
    sa.pulls = a.pulls;
    sa.korean = !a.english;
    sa.scale = a.scale >= 1 && a.scale <= 8 ? a.scale : 3;
    return sa;
}
