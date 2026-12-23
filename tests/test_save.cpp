// 저장 검사 (기획안 7장·10장 M5 "세이브를 일부러 깨뜨려도 .bak 으로 복구된다").
// 문자열 왕복·값 자르기 + 임시 폴더에서 실제 파일 흐름(.tmp → .bak → 교체, 깨진 파일 보존)을 돌린다.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdio>
#include <string>

#include "../src/save.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) ++gPass;                                                       \
        else { ++gFail; std::printf("실패 %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static bool same(const econ::State& a, const Garden& g, const econ::State& b, const Garden& h) {
    if (a.dew != b.dew || a.frac != b.frac || a.pending != b.pending || a.dayKey != b.dayKey ||
        a.dayInputDew != b.dayInputDew || a.totalInputs != b.totalInputs || a.totalDew != b.totalDew ||
        a.nightSec != b.nightSec || a.pets != b.pets || a.achDone != b.achDone)
        return false;
    if (g.boughtExpand != h.boughtExpand || g.boughtAdopt != h.boughtAdopt || g.owned != h.owned) return false;
    for (int c = 0; c < kMaxCells; ++c)
        if (g.placed[c] != h.placed[c]) return false;
    return true;
}

// 모스링 쪽을 보지 않는 검사용 짧은 꼴 (모스링 쪽은 6-2 가 본다)
static MossState gMoss;
static std::string save_encode(const econ::State& e, const Garden& g) { return save_encode(e, g, gMoss); }
static bool save_decode(const std::string& t, econ::State& e, Garden& g) { MossState m; return save_decode(t, e, g, m); }
static Load slot_load_game(SaveSlot& s, econ::State& e, Garden& g) { MossState m; return slot_load_game(s, e, g, m); }
static bool slot_store_game(const SaveSlot& s, const econ::State& e, const Garden& g) { return slot_store_game(s, e, g, gMoss); }

static void write_raw(const std::wstring& path, const char* text) {
    FILE* f = nullptr;
    _wfopen_s(&f, path.c_str(), L"wb");
    if (f) { std::fputs(text, f); std::fclose(f); }
}
static std::string read_raw(const std::wstring& path) {
    std::string s;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"rb") != 0 || !f) return s;
    char buf[1024];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
    std::fclose(f);
    return s;
}
static bool exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static int count_corrupt(const std::wstring& dir) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*.corrupt-*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int n = 0;
    do ++n; while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}
static void clean(const std::wstring& dir) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) DeleteFileW((dir + L"\\" + fd.cFileName).c_str());
    while (FindNextFileW(h, &fd));
    FindClose(h);
}

int main() {
    // 진행 중인 상태 하나
    econ::State e;
    e.dew = 1234567;
    e.frac = 0.375;
    e.pending = 37;
    e.dayKey = 20261222;
    e.dayInputDew = 812; // 소프트캡 상태도 남아야 재시작으로 초기화되지 않는다
    e.totalInputs = 9876543210LL;
    e.totalDew = 55555;
    e.nightSec = 1234.625;
    e.pets = 42;
    e.achDone = 0x80000207u; // 맨 위 비트 = 새 버전이 더한 업적. 지워지면 안 된다
    Garden g;
    garden_init(g);
    g.boughtExpand = 3; // 112px = 7칸
    g.boughtAdopt = 4;
    g.owned = 0b10100101;
    g.placed[0] = 0;
    g.placed[3] = 7;
    g.placed[6] = 2;

    // 1) 문자열 왕복이 같다
    {
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(save_decode(save_encode(e, g), e2, g2));
        CHECK(same(e, g, e2, g2));
    }
    // 2) 깨진 JSON 은 false, 결과는 그대로
    {
        const std::string deep = "{\"x\":" + std::string(40, '[') + std::string(40, ']') + "}"; // 중첩 16 넘음
        const std::string bad[] = {"", "{", "{\"dew\":5", "{\"dew\":}", "{\"dew\":5,}", "[1,2]", "{\"dew\":5} x",
                                   std::string("{\"dew\":5}\0", 10), std::string("{\"d\0w\":5", 8), deep};
        for (const std::string& t : bad) {
            econ::State e2 = e;
            Garden g2 = g;
            CHECK(!save_decode(t, e2, g2));
            CHECK(same(e, g, e2, g2));
        }
    }
    // 3) 음수·상한 초과·잘못된 배치는 잘린다
    {
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(save_decode("{\"dew\":-5,\"boughtExpand\":99,\"boughtAdopt\":-1,\"owned\":3,\"frac\":7,"
                          "\"placed\":[1,1,5,0,9,-7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]}",
                          e2, g2));
        CHECK(e2.dew == 0 && e2.frac == 0);
        CHECK(g2.boughtExpand == econ::kMaxExpand && g2.boughtAdopt == 0 && g2.owned == 3);
        CHECK(g2.placed[0] == 1);  // 가진 장식
        CHECK(g2.placed[1] == -1); // 같은 장식 두 번째
        CHECK(g2.placed[2] == -1); // 안 가진 장식
        CHECK(g2.placed[3] == 0);
        CHECK(g2.placed[4] == -1 && g2.placed[5] == -1); // 범위 밖 번호
        CHECK(g2.placed[6] == -1); // 0 은 이미 놓임
        CHECK(garden_placed_count(g2) == 2);
    }
    // 4) 정원 폭 밖 칸의 배치는 버린다 (넓히기 0번 = 4칸)
    {
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(save_decode("{\"owned\":1,\"placed\":[-1,-1,-1,-1,0]}", e2, g2));
        CHECK(g2.placed[4] == -1 && garden_placed_count(g2) == 0);
    }
    // 5) 모르는 키·다른 형식 값·BOM 은 무시하고 읽는다 (새 버전 세이브를 옛 버전이 깨뜨리지 않게)
    {
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(save_decode("\xEF\xBB\xBF{\"version\":9,\"name\":\"a\\\"b\",\"extra\":{\"x\":[1,{\"y\":null}],\"z\":true},"
                          "\"dew\":\"oops\",\"totalDew\":42}",
                          e2, g2));
        CHECK(e2.dew == 0 && e2.totalDew == 42);
        // 터무니없는 숫자는 상한·하한으로
        CHECK(save_decode("{\"dew\":1e400,\"totalDew\":-1e400,\"frac\":-0,\"boughtAdopt\":1e400}", e2, g2));
        CHECK(e2.dew == 1000000000000000LL && e2.totalDew == 0 && e2.frac == 0 && g2.boughtAdopt == econ::kMaxAdopt);
    }
    // 5-2) 업적 값: 범위 밖은 자르고, 업적 키가 없는 세이브(M5-1)는 0 에서 시작한다
    {
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(save_decode("{\"nightSec\":1e9,\"pets\":-3,\"achDone\":1e400}", e2, g2));
        CHECK(e2.nightSec == 1800 && e2.pets == 0 && e2.achDone == 0); // 터무니없는 비트 값은 0 — 다시 판정된다
        CHECK(save_decode("{\"nightSec\":-1,\"achDone\":-1}", e2, g2) && e2.nightSec == 0 && e2.achDone == 0);
        e2 = e; // 앞선 값이 남아 있어도 0 으로 읽혀야 한다
        CHECK(save_decode("{\"version\":1,\"dew\":7}", e2, g2));
        CHECK(e2.dew == 7 && e2.nightSec == 0 && e2.pets == 0 && e2.achDone == 0);
    }
    // 6) 설정 왕복과 자르기
    {
        Settings s;
        s.scale = 4;
        s.topmost = false;
        s.sound = true;
        s.stripX = -640;
        Settings t;
        CHECK(settings_decode(settings_encode(s), t));
        CHECK(t.scale == 4 && !t.topmost && t.sound && t.stripX == -640);
        CHECK(settings_decode("{\"scale\":9}", t) && t.scale == 4 && t.topmost && t.stripX == 0); // 옛 파일엔 stripX 가 없다
        CHECK(settings_decode("{\"stripX\":1e400}", t) && t.stripX == 100000);
        CHECK(!settings_decode("{scale:2}", t));
    }

    // 6-2) 뽑기·꾸미기·웅덩이·등불 왕복
    {
        econ::State a = e;
        a.puddle = 13;
        a.puddleAcc = 120.5;
        Garden ga = g;
        ga.lanternLit = false;
        MossState m;
        m.kit.theme = 3;
        m.kit.accessory = kAccMixed;
        m.kit.ownThemes = 0b10001001u; // 0·3·7
        m.kit.ownAccs = 0b1000000101u; // 0·2·9
        for (int k = 0; k < econ::kUpgCount; ++k) a.upg[k] = k + 1;
        m.dex.sinceRare = 3;
        m.dex.rng = 4294967295u;
        for (int i = 0; i < gacha::kSpecies; ++i) m.dex.stars[i] = static_cast<uint8_t>(i % 4);
        for (int i = 0; i < econ::kMaxMosslings; ++i) m.species[i] = static_cast<int8_t>(i < 5 ? 39 - i : -1);
        for (int i = 0; i < econ::kMaxMosslings; ++i) m.togetherSec[i] = i * 7201;
        econ::State b;
        Garden gb;
        garden_init(gb);
        MossState n;
        CHECK(save_decode(save_encode(a, ga, m), b, gb, n));
        CHECK(same(a, ga, b, gb) && b.puddle == 13 && b.puddleAcc == 120.5 && !gb.lanternLit);
        CHECK(n.kit.theme == 3 && n.kit.accessory == kAccMixed && n.dex.sinceRare == 3 && n.dex.rng == 4294967295u);
        CHECK(n.kit.ownThemes == m.kit.ownThemes && n.kit.ownAccs == m.kit.ownAccs);
        for (int k = 0; k < econ::kUpgCount; ++k) CHECK(b.upg[k] == k + 1);
        bool all = true;
        for (int i = 0; i < gacha::kSpecies; ++i) all = all && n.dex.stars[i] == m.dex.stars[i];
        for (int i = 0; i < econ::kMaxMosslings; ++i) all = all && n.species[i] == m.species[i] && n.togetherSec[i] == m.togetherSec[i];
        CHECK(all);
        // 깨진 JSON 이면 모스링 쪽도 그대로
        CHECK(!save_decode("{\"theme\":0,\"stars\":[1,2}", b, gb, n));
        CHECK(n.kit.theme == 3 && n.dex.stars[1] == 1);
    }
    // 6-2b) 경제 개편 이전 세이브(버전 1): 누적 이슬로 열려 있던 꾸미기는 가진 것으로 넘어오고, 업그레이드는 0
    {
        econ::State b;
        Garden gb;
        garden_init(gb);
        MossState n;
        CHECK(save_decode("{\"version\":1,\"dew\":3,\"totalDew\":4500,\"theme\":2,\"accessory\":3}", b, gb, n));
        CHECK(kit_theme_owned(n.kit, 2) && !kit_theme_owned(n.kit, 3) && n.kit.theme == 2);
        CHECK(kit_acc_owned(n.kit, 3) && !kit_acc_owned(n.kit, 4) && kit_acc_for(n.kit, 0) == 3);
        for (int k = 0; k < econ::kUpgCount; ++k) CHECK(b.upg[k] == 0);
        // 업그레이드 단계·보유 비트는 범위로 자른다
        CHECK(save_decode("{\"upg\":[99,-4,2],\"ownThemes\":1e9,\"ownAccs\":-7}", b, gb, n));
        CHECK(b.upg[0] == econ::kUpgMax[0] && b.upg[1] == 0 && b.upg[2] == 2 && b.upg[3] == 0);
        CHECK(n.kit.ownThemes == (1u << kThemeCount) - 1 && n.kit.ownAccs == 0);
    }
    // 6-3) 뽑기·꾸미기 값 자르기, 키가 없는 저장
    {
        econ::State b;
        Garden gb;
        garden_init(gb);
        MossState n;
        n.dex.rng = 77;
        CHECK(save_decode("{\"totalDew\":100,\"theme\":3,\"accessory\":99,\"sinceRare\":50,\"rng\":0,\"puddle\":999,"
                          "\"puddleAcc\":1e9,\"stars\":[9,-3,2],\"moss\":[40,-1,39,1e400,5],\"mossSec\":[-5,1e400,7]}",
                          b, gb, n));
        CHECK(n.kit.theme == 0); // 옛 세이브(가진 것 키 없음): 누적 100 이면 테마 3은 예전에도 잠겨 있었다
        CHECK(n.kit.accessory == kAccMixed && n.dex.sinceRare == gacha::kPity);
        CHECK(n.dex.rng == 77); // 0 이면 뽑기가 한 종류로 굳는다 → 부르는 쪽 씨앗을 쓴다
        CHECK(b.puddle == econ::kPuddleMaxAll && b.puddleAcc == 0);
        CHECK(n.dex.stars[0] == gacha::kMaxStars && n.dex.stars[1] == 0 && n.dex.stars[2] == 2 && n.dex.stars[3] == 0);
        CHECK(n.species[0] == -1 && n.species[1] == -1 && n.species[2] == 39 && n.species[3] == -1 && n.species[4] == 5);
        CHECK(n.togetherSec[0] == 0 && n.togetherSec[1] == 1000000 && n.togetherSec[2] == 7 && n.togetherSec[3] == 0);
        CHECK(save_decode("{\"dew\":5}", b, gb, n));
        CHECK(gb.lanternLit && n.kit.theme == 0 && n.kit.accessory == kAccNone && n.species[0] == -1 && n.dex.rng == 77);
    }

    // ── 실제 파일 흐름 (임시 폴더)
    wchar_t tmpBase[MAX_PATH];
    GetTempPathW(MAX_PATH, tmpBase);
    const std::wstring dir = std::wstring(tmpBase) + L"deskmoss-test-save";
    CreateDirectoryW(dir.c_str(), nullptr);
    clean(dir);
    SaveSlot slot;
    slot.path = dir + L"\\save.json";
    RemoveDirectoryW(slot.path.c_str()); // 앞선 실행이 13번 도중 멈췄으면 남아 있다
    const std::wstring bak = slot.path + L".bak";

    // 7) 처음: 파일 없음 → 새로 시작, 저장 → 다시 읽으면 같다. .tmp 는 남지 않는다
    {
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(slot_load_game(slot, e2, g2) == Load::Fresh && slot.writable);
        CHECK(slot_store_game(slot, e, g));
        CHECK(!exists(slot.path + L".tmp") && !exists(bak)); // 첫 저장은 남길 이전 파일이 없다
        CHECK(slot_load_game(slot, e2, g2) == Load::Main && same(e, g, e2, g2));
    }
    // 8) 두 번째 저장 → .bak 은 직전 내용
    econ::State eNew = e;
    eNew.dew = 999;
    {
        const std::string first = read_raw(slot.path);
        CHECK(slot_store_game(slot, eNew, g));
        CHECK(read_raw(bak) == first);
    }
    // 9) 본 파일이 깨지면 .bak 에서 복구, 깨진 파일은 보존, 다음 저장이 멀쩡한 .bak 을 덮지 않는다
    {
        write_raw(slot.path, "{\"dew\":12");
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(slot_load_game(slot, e2, g2) == Load::Backup && same(e, g, e2, g2));
        CHECK(count_corrupt(dir) == 1 && !exists(slot.path) && slot.writable);
        const std::string goodBak = read_raw(bak);
        CHECK(slot_store_game(slot, e2, g2));
        CHECK(read_raw(bak) == goodBak); // 본 파일이 없었으니 .bak 은 그대로
    }
    // 10) 본 파일이 0바이트(전원 꺼짐)여도 .bak 으로
    {
        write_raw(slot.path, "");
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(slot_load_game(slot, e2, g2) == Load::Backup && same(e, g, e2, g2));
        CHECK(count_corrupt(dir) == 2);
    }
    // 11) 본 파일이 없고 .bak 만 있어도 .bak 으로 (교체 도중 꺼진 경우)
    {
        DeleteFileW(slot.path.c_str());
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(slot_load_game(slot, e2, g2) == Load::Backup && same(e, g, e2, g2));
    }
    // 12) 둘 다 깨지면 새로 시작, 둘 다 보존
    {
        write_raw(slot.path, "garbage");
        write_raw(bak, "{");
        econ::State e2;
        Garden g2;
        garden_init(g2);
        e2.dew = 77;
        CHECK(slot_load_game(slot, e2, g2) == Load::Fresh && e2.dew == 77);
        CHECK(count_corrupt(dir) == 4 && !exists(slot.path) && !exists(bak));
    }
    // 13) 읽을 수 없는 본 파일(폴더가 같은 이름으로 있음)이면 쓰기를 막아 덮어쓰지 않는다
    {
        clean(dir);
        CreateDirectoryW(slot.path.c_str(), nullptr);
        SaveSlot s2;
        s2.path = slot.path;
        econ::State e2;
        Garden g2;
        garden_init(g2);
        slot_load_game(s2, e2, g2);
        CHECK(!s2.writable);
        CHECK(!slot_store_game(s2, e, g));
        RemoveDirectoryW(slot.path.c_str());
    }
    // 13-2) 다른 프로그램이 공유 없이 잡고 있는 본 파일, .bak 없음: 새로 시작하게 되니 쓰기를 막는다. 풀리면 다시 정상
    {
        CHECK(slot_store_game(slot, e, g));
        HANDLE lock = CreateFileW(slot.path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        CHECK(lock != INVALID_HANDLE_VALUE);
        SaveSlot s2;
        s2.path = slot.path;
        econ::State e2;
        Garden g2;
        garden_init(g2);
        slot_load_game(s2, e2, g2);
        CHECK(!s2.writable && !slot_store_game(s2, eNew, g));
        CloseHandle(lock);
        SaveSlot s3;
        s3.path = slot.path;
        CHECK(slot_load_game(s3, e2, g2) == Load::Main && same(e, g, e2, g2) && s3.writable);
    }
    // 13-2b) 본 파일은 잠겼지만 .bak 은 읽힌다: .bak 으로 이어서 하고 쓰기는 열어 둔다.
    //       잠긴 동안 저장은 실패, 풀리면 저장되고 못 읽던 본 파일(eNew)은 .bak 으로 남는다
    {
        clean(dir);
        CHECK(slot_store_game(slot, e, g) && slot_store_game(slot, eNew, g)); // .bak = e, 본 = eNew
        HANDLE lock = CreateFileW(slot.path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        CHECK(lock != INVALID_HANDLE_VALUE);
        SaveSlot s4;
        s4.path = slot.path;
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(slot_load_game(s4, e2, g2) == Load::Backup && same(e, g, e2, g2) && s4.writable);
        CHECK(!slot_store_game(s4, e2, g2));
        CloseHandle(lock);
        CHECK(slot_store_game(s4, e2, g2));
        CHECK(read_raw(slot.path + L".bak") == save_encode(eNew, g));
    }
    // 13-3) 한 번에 하나만 켜진다 (테스트 전용 이름 — 게임이 켜져 있어도 통과)
    { // 새 버전 세이브: 읽을 수 있는 만큼 이어서 하되 덮어쓰지 않는다. 꼭 있어야 할 키가 없으면 깨진 파일로 본다
        SaveSlot s5 = slot;
        econ::State e2;
        Garden g2;
        garden_init(g2);
        write_raw(slot.path + L".bak", save_encode(e, g).c_str());
        const char* newer = "{\"version\":99,\"dew\":5,\"later\":[1]}";
        write_raw(slot.path, newer);
        CHECK(slot_load_game(s5, e2, g2) == Load::Main && e2.dew == 5 && !s5.writable);
        CHECK(!slot_store_game(s5, e2, g2) && read_raw(slot.path) == newer);
        for (const char* t : {"{}", "{\"dew\":5}", "{\"version\":1,\"dew\":\"oops\"}", "{\"version\":0,\"dew\":5}"}) {
            SaveSlot s6 = slot;
            const int before = count_corrupt(dir);
            write_raw(slot.path, t);
            CHECK(slot_load_game(s6, e2, g2) == Load::Backup && same(e, g, e2, g2) && s6.writable);
            CHECK(count_corrupt(dir) == before + 1);
        }
    }
    CHECK(save_single_instance(L"Local\\DeskMoss.Instance.Test"));
    CHECK(!save_single_instance(L"Local\\DeskMoss.Instance.Test"));
    // 13-4) 관리자 권한으로 켜진 게임의 뮤텍스는 열 수 없다(접근 거부) — 그래도 이미 켜진 것으로 본다
    {
        SECURITY_DESCRIPTOR sd;
        InitializeSecurityDescriptor(&sd, SECURITY_DESCRIPTOR_REVISION);
        ACL acl;
        InitializeAcl(&acl, sizeof acl, ACL_REVISION); // 빈 ACL = 아무도 못 연다
        SetSecurityDescriptorDacl(&sd, TRUE, &acl, FALSE);
        SECURITY_ATTRIBUTES sa{sizeof sa, &sd, FALSE};
        HANDLE denied = CreateMutexW(&sa, FALSE, L"Local\\DeskMoss.Instance.TestDenied");
        CHECK(denied != nullptr);
        CHECK(!save_single_instance(L"Local\\DeskMoss.Instance.TestDenied"));
        if (denied) CloseHandle(denied);
    }
    // 14) 경로가 빈 슬롯(개발용 실행)은 아무것도 안 한다
    {
        SaveSlot none;
        econ::State e2;
        Garden g2;
        garden_init(g2);
        CHECK(slot_load_game(none, e2, g2) == Load::Fresh);
        CHECK(!slot_store_game(none, e, g));
    }
    clean(dir);
    RemoveDirectoryW(dir.c_str());

    std::printf("save: %d 통과, %d 실패\n", gPass, gFail);
    return gFail ? 1 : 0;
}
