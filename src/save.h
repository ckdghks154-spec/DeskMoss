#pragma once
// 저장·불러오기 (기획안 7장, M5). raylib 없음 — 파일은 Win32 API 로 다룬다
// (R3 는 raylib.h 와 windows.h 를 한 파일에 두지 말라는 것이라 이 파일은 괜찮다).
// tests/test_save.cpp 가 검사한다.
//
// 파일 하나 = 본 파일 + .tmp(쓰는 중) + .bak(직전 본 파일).
// 쓰기: .tmp 에 쓰고 디스크까지 내린 뒤 → 본 파일을 .bak 으로 복사 → .tmp 를 본 파일로 교체.
// 읽기: 본 파일 → 없거나 깨졌으면 .bak. 깨진 파일은 지우지 않고 <이름>.corrupt-<시각>.json 으로 옮긴다
//       (옮겨 두지 않으면 다음 저장이 깨진 본 파일을 .bak 위에 복사해 멀쩡한 마지막 사본을 날린다).
#include <string>

#include "econ.h"
#include "gacha.h"
#include "garden.h"
#include "kit.h"

constexpr int kSaveVersion = 3; // 2: 성장 업그레이드·꾸미기 구매(2026-12 경제 개편). 3: 별가루·축복·행운·반짝이는 정원. 출시 뒤 저장 항목을 더할 때마다 올린다 — 옛 버전은 더 높은 번호를 읽기만 하고 덮어쓰지 않는다

struct Settings {        // settings.local.json — 이 PC 전용, Steam 클라우드 제외
    int scale = 3;       // 2·3·4
    bool topmost = true;
    bool sound = false;
    int stripX = 0;      // 띠를 기본 위치에서 가로로 옮긴 거리 (화면 픽셀, 화면 밖이면 띄울 때 잘린다)
};

struct MossState {       // 모스링 쪽 상태: 꾸미기 · 도감 · 정원에 있는 모스링
    Kit kit;
    gacha::Collection dex; // 저장에 rng 가 없거나 0 이면 부르는 쪽이 넣어 둔 씨앗을 쓴다 (0 이면 xorshift 가 멈춘다)
    int togetherSec[econ::kMaxMosslings] = {}; // 자리 → 깨어 함께한 시간(초). 새잎·꽃 (growth.h)
    int8_t species[econ::kMaxMosslings] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}; // 자리 → 종류, -1 = 모름
};

// 문자열 ↔ 상태. 깨진 JSON 이면 false, 이때 out 은 그대로 둔다.
// 모르는 키는 무시하고, 값은 허용 범위로 자른다.
std::string save_encode(const econ::State& eco, const Garden& g, const MossState& m);
bool save_decode(const std::string& text, econ::State& eco, Garden& g, MossState& m);
std::string settings_encode(const Settings& s);
bool settings_decode(const std::string& text, Settings& s);

struct SaveSlot {
    std::wstring path;      // 비어 있으면 읽지도 쓰지도 않는다 (개발용 실행)
    bool writable = true;   // 깨진 파일을 못 옮겼거나, 못 읽는 파일 때문에 새로 시작했거나, 새 버전이 쓴 파일이면 false — 덮어써서 날리지 않게
};
enum class Load { Fresh, Main, Backup };

// %APPDATA%\DeskMoss\<name>. 폴더가 없으면 만든다. 실패하면 path 가 빈 슬롯
SaveSlot save_slot(const wchar_t* name);

// 이미 켜진 Desk Moss 가 있으면 false. 둘이 번갈아 저장하면 한쪽에서 산 것이 사라진다
bool save_single_instance(const wchar_t* name = L"Local\\DeskMoss.Instance"); // 테스트는 다른 이름 (게임이 켜져 있어도 통과)

Load slot_load_game(SaveSlot& s, econ::State& eco, Garden& g, MossState& m);
bool slot_store_game(const SaveSlot& s, const econ::State& eco, const Garden& g, const MossState& m);
Load slot_load_settings(SaveSlot& s, Settings& cfg);
bool slot_store_settings(const SaveSlot& s, const Settings& cfg);
