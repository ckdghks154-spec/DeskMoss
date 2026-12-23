#include "save.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <io.h>

#include "achievements.h"
#include "stardust.h"

namespace {
// ── 아주 작은 JSON 읽기 (외부 라이브러리 없음). 최상위 객체 하나, 값은 숫자·숫자 배열만 쓴다.
//    다른 값(문자열·객체·true 등)은 건너뛰어, 새 버전이 키를 더해도 옛 버전이 깨진 파일로 보지 않는다.
struct Parser {
    const char* p;
    const char* e;
    void ws() { while (p < e && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p; }
    bool lit(char c) {
        ws();
        if (p < e && *p == c) { ++p; return true; }
        return false;
    }
    bool word(const char* w) {
        ws();
        const char* q = p;
        for (; *w; ++w, ++q)
            if (q >= e || *q != *w) return false;
        p = q;
        return true;
    }
    bool str(std::string* out) {
        ws();
        if (p >= e || *p != '"') return false;
        for (++p; p < e && *p != '"'; ++p) {
            if (*p == '\\' && ++p >= e) return false;
            if (out) out->push_back(*p);
        }
        if (p >= e) return false;
        ++p;
        return true;
    }
    bool num(double* out) {
        ws();
        const char* s = p;
        while (p < e && ((*p >= '0' && *p <= '9') || *p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E')) ++p;
        if (p == s || p - s > 40) return false;
        char buf[48];
        std::memcpy(buf, s, static_cast<size_t>(p - s));
        buf[p - s] = 0;
        char* end = nullptr;
        *out = std::strtod(buf, &end);
        return end == buf + (p - s);
    }
    bool value(int depth) { // 어떤 값이든 건너뛴다
        if (depth > 16) return false;
        ws();
        if (p >= e) return false;
        if (*p == '"') return str(nullptr);
        if (*p == '{' || *p == '[') {
            const char close = *p == '{' ? '}' : ']';
            const bool obj = *p == '{';
            ++p;
            if (lit(close)) return true;
            do {
                if (obj && (!str(nullptr) || !lit(':'))) return false;
                if (!value(depth + 1)) return false;
            } while (lit(','));
            return lit(close);
        }
        if (word("true") || word("false") || word("null")) return true;
        double d;
        return num(&d);
    }
};

// 최상위 객체의 키마다 on(key, P) 를 부른다. on 이 false 면(모르는 키·다른 형식) 그 값을 건너뛴다
template <class F>
bool parse_object(const std::string& text, F on) {
    Parser P{text.data(), text.data() + text.size()};
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF) P.p += 3; // 메모장이 붙이는 UTF-8 BOM
    if (!P.lit('{')) return false;
    if (!P.lit('}')) {
        do {
            std::string key;
            if (!P.str(&key) || !P.lit(':')) return false;
            const char* at = P.p;
            if (!on(key, P)) {
                P.p = at;
                if (!P.value(0)) return false;
            }
        } while (P.lit(','));
        if (!P.lit('}')) return false;
    }
    P.ws();
    return P.p == P.e;
}

int64_t clamp_i(double d, int64_t lo, int64_t hi) {
    if (!(d >= static_cast<double>(lo))) return lo; // NaN 도 여기로
    if (d >= static_cast<double>(hi)) return hi;
    return static_cast<int64_t>(d);
}

// 숫자 배열을 읽는다. 빠진 자리와 음수는 -1, n 을 넘는 값은 버린다. 배열이 아니면 false (out 은 그대로)
template <int N>
bool int_array(Parser& P, int (&out)[N]) {
    int tmp[N];
    for (int& c : tmp) c = -1;
    if (!P.lit('[')) return false;
    if (!P.lit(']')) {
        int i = 0;
        do {
            double d;
            if (!P.num(&d)) return false;
            if (i < N) tmp[i] = static_cast<int>(clamp_i(d, -1, 1000000));
            ++i;
        } while (P.lit(','));
        if (!P.lit(']')) return false;
    }
    for (int i = 0; i < N; ++i) out[i] = tmp[i];
    return true;
}
template <class T>
std::string int_list(const T* v, int n) {
    std::string s = "[";
    for (int i = 0; i < n; ++i) s += (i ? "," : "") + std::to_string(v[i]);
    return s + "]";
}
constexpr int64_t kMaxCount = 1000000000000000LL; // 1e15 — double 로 정확히 읽히는 범위 안

// ── 파일
enum class Read { Ok, Missing, Error };

Read read_file(const std::wstring& path, std::string& out) {
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        const DWORD err = GetLastError();
        return (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) ? Read::Missing : Read::Error;
    }
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"rb") != 0 || !f) return Read::Error;
    out.clear();
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) {
        out.append(buf, n);
        if (out.size() > (1u << 20)) break; // 1MB 넘으면 우리 파일이 아니다 → 깨진 것으로 본다
    }
    const bool bad = std::ferror(f) != 0;
    std::fclose(f);
    return bad ? Read::Error : Read::Ok;
}

// .tmp 에 쓰고 디스크까지 내린다 (MOVEFILE_WRITE_THROUGH 는 이름 바꾸기만 내리고 내용은 안 내린다)
bool write_durable(const std::wstring& path, const std::string& text) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"wb") != 0 || !f) return false;
    bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    ok = std::fflush(f) == 0 && ok;
    ok = _commit(_fileno(f)) == 0 && ok;
    ok = std::fclose(f) == 0 && ok;
    if (!ok) DeleteFileW(path.c_str());
    return ok;
}

bool store_text(const SaveSlot& s, const std::string& text) {
    if (s.path.empty() || !s.writable) return false;
    const std::wstring tmp = s.path + L".tmp", bak = s.path + L".bak";
    if (!write_durable(tmp, text)) return false;
    // 본 파일을 복사로 .bak 에 남긴다 (옮기면 다음 줄 전에 꺼질 때 본 파일이 없다). 실패해도 .bak 은 한 판 묵을 뿐
    if (GetFileAttributesW(s.path.c_str()) != INVALID_FILE_ATTRIBUTES) CopyFileW(s.path.c_str(), bak.c_str(), FALSE);
    for (int i = 0; i < 5; ++i) { // 백신·클라우드 동기화가 본 파일을 잠깐 잡고 있으면 교체가 실패한다
        if (MoveFileExW(tmp.c_str(), s.path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
        Sleep(100);
    }
    return false;
}

// 깨진 파일을 <이름>.corrupt-YYYYMMDD-HHMMSS.json 으로 옮겨 보존한다
bool keep_corrupt(const std::wstring& path) {
    std::wstring base = path;
    if (base.size() > 5 && base.compare(base.size() - 5, 5, L".json") == 0) base.resize(base.size() - 5);
    SYSTEMTIME t;
    GetLocalTime(&t);
    for (int i = 0; i < 100; ++i) { // 같은 초에 또 깨지면 이름 뒤에 번호
        wchar_t stamp[48];
        swprintf_s(stamp, L".corrupt-%04u%02u%02u-%02u%02u%02u%s%.0d.json", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute,
                   t.wSecond, i ? L"-" : L"", i);
        if (MoveFileExW(path.c_str(), (base + stamp).c_str(), MOVEFILE_WRITE_THROUGH)) return true;
        if (GetLastError() != ERROR_ALREADY_EXISTS && GetLastError() != ERROR_FILE_EXISTS) return false;
    }
    return false;
}

// 본 파일 → .bak 순서로 읽는다. 깨진 파일을 보존하지 못하면 쓰기를 막는다.
// 못 읽은 파일이 있어도 .bak 을 읽었으면 쓴다 — 잃는 것은 저장 한 번 사이뿐이고, 막으면 이번 판 전체를 잃는다
// (다음 저장이 본 파일을 .bak 으로 복사하므로 못 읽던 본 파일도 남는다). 새로 시작하게 되면 쓰기를 막는다
template <class F>
Load load_slot(SaveSlot& s, F decode) {
    if (s.path.empty()) return Load::Fresh;
    const std::wstring files[2] = {s.path, s.path + L".bak"};
    bool unreadable = false;
    for (int i = 0; i < 2; ++i) {
        std::string text;
        Read r = read_file(files[i], text);
        for (int t = 0; r == Read::Error && t < 5; ++t) { // 잠깐 잠긴 경우는 기다렸다 다시 읽는다
            Sleep(200);
            r = read_file(files[i], text);
        }
        if (r == Read::Missing) continue;
        if (r == Read::Error) { unreadable = true; continue; }
        if (decode(text)) return i == 0 ? Load::Main : Load::Backup;
        if (!keep_corrupt(files[i])) s.writable = false;
    }
    if (unreadable) s.writable = false;
    return Load::Fresh;
}
} // namespace

std::string save_encode(const econ::State& eco, const Garden& g, const MossState& m) {
    char buf[640];
    int n = std::snprintf(buf, sizeof buf,
                          "{\n\"version\":%d,\n\"dew\":%lld,\n\"frac\":%.17g,\n\"pending\":%d,\n\"dayKey\":%d,\n"
                          "\"dayInputDew\":%d,\n\"totalInputs\":%lld,\n\"totalDew\":%lld,\n\"boughtExpand\":%d,\n"
                          "\"boughtAdopt\":%d,\n\"owned\":%d,\n\"nightSec\":%.17g,\n\"pets\":%d,\n\"achDone\":%u,\n\"placed\":",
                          kSaveVersion, static_cast<long long>(eco.dew), eco.frac, eco.pending, eco.dayKey, eco.dayInputDew,
                          static_cast<long long>(eco.totalInputs), static_cast<long long>(eco.totalDew), g.boughtExpand,
                          g.boughtAdopt, static_cast<int>(g.owned), eco.nightSec, eco.pets, eco.achDone);
    std::string s(buf, static_cast<size_t>(n));
    s += int_list(g.placed, kMaxCells);
    s += ",\n\"lanternLit\":" + std::to_string(g.lanternLit ? 1 : 0);
    s += ",\n\"puddle\":" + std::to_string(eco.puddle);
    s += ",\n\"puddleAcc\":" + std::to_string(eco.puddleAcc);
    s += ",\n\"theme\":" + std::to_string(m.kit.theme);
    s += ",\n\"accessory\":" + std::to_string(m.kit.accessory);
    s += ",\n\"sinceRare\":" + std::to_string(m.dex.sinceRare);
    s += ",\n\"rng\":" + std::to_string(m.dex.rng);
    s += ",\n\"stars\":" + int_list(m.dex.stars, gacha::kSpecies);
    s += ",\n\"moss\":" + int_list(m.species, econ::kMaxMosslings);
    s += ",\n\"mossSec\":" + int_list(m.togetherSec, econ::kMaxMosslings);
    s += ",\n\"upg\":" + int_list(eco.upg, econ::kUpgCount);
    s += ",\n\"ownThemes\":" + std::to_string(m.kit.ownThemes);
    s += ",\n\"ownAccs\":" + std::to_string(m.kit.ownAccs);
    s += ",\n\"stardust\":" + std::to_string(eco.stardust);
    s += ",\n\"blessing\":" + std::to_string(eco.blessing) + ",\n\"luck\":" + std::to_string(eco.luck);
    s += ",\n\"sparkle\":" + std::to_string((m.kit.sparkleOwned ? 1 : 0) | (m.kit.sparkle ? 2 : 0));
    s += "\n}\n";
    return s;
}

bool save_decode(const std::string& text, econ::State& eco, Garden& g, MossState& m) {
    econ::State e;
    Garden ng;
    garden_init(ng);
    MossState nm;
    nm.dex.rng = m.dex.rng;
    int placed[kMaxCells], stars[gacha::kSpecies], moss[econ::kMaxMosslings], upg[econ::kUpgCount];
    for (int& c : upg) c = 0;
    bool sawOwn = false; // 꾸미기 구매 이전(버전 1) 세이브면 없다 → 예전 해금 기준으로 넘겨 준다
    for (int& c : placed) c = -1;
    for (int& c : stars) c = -1;
    for (int& c : moss) c = -1;
    const bool ok = parse_object(text, [&](const std::string& k, Parser& P) {
        if (k == "placed") return int_array(P, placed);
        if (k == "stars") return int_array(P, stars);
        if (k == "moss") return int_array(P, moss);
        if (k == "mossSec") return int_array(P, nm.togetherSec);
        if (k == "upg") return int_array(P, upg);
        double d;
        if (!P.num(&d)) return false;
        if (k == "dew") e.dew = clamp_i(d, 0, kMaxCount);
        else if (k == "frac") e.frac = (d >= 0 && d < 1) ? d : 0;
        else if (k == "pending") e.pending = static_cast<int>(clamp_i(d, 0, econ::kSoftCapInputsPerDew - 1));
        else if (k == "dayKey") e.dayKey = static_cast<int>(clamp_i(d, 0, 99991231));
        else if (k == "dayInputDew") e.dayInputDew = static_cast<int>(clamp_i(d, 0, 1000000000));
        else if (k == "totalInputs") e.totalInputs = clamp_i(d, 0, kMaxCount);
        else if (k == "totalDew") e.totalDew = clamp_i(d, 0, kMaxCount);
        else if (k == "puddle") e.puddle = static_cast<int>(clamp_i(d, 0, econ::kPuddleMaxAll));
        else if (k == "ownThemes") { nm.kit.ownThemes = static_cast<uint32_t>(clamp_i(d, 0, (1 << kThemeCount) - 1)) | 1u; sawOwn = true; }
        else if (k == "stardust") e.stardust = clamp_i(d, 0, kMaxCount);
        else if (k == "blessing") e.blessing = static_cast<int>(clamp_i(d, 0, dust::kBlessMax));
        else if (k == "luck") e.luck = static_cast<int>(clamp_i(d, 0, dust::kLuckMax));
        else if (k == "sparkle") { const int b = static_cast<int>(clamp_i(d, 0, 3)); nm.kit.sparkleOwned = b & 1; nm.kit.sparkle = (b & 3) == 3; }
        else if (k == "ownAccs") { nm.kit.ownAccs = static_cast<uint32_t>(clamp_i(d, 0, (1 << kAccCount) - 1)); sawOwn = true; }
        else if (k == "puddleAcc") e.puddleAcc = (d >= 0 && d < econ::kPuddleSec) ? d : 0;
        else if (k == "lanternLit") ng.lanternLit = d != 0;
        else if (k == "theme") nm.kit.theme = static_cast<int>(clamp_i(d, 0, kThemeCount - 1));
        else if (k == "accessory") nm.kit.accessory = static_cast<int>(clamp_i(d, kAccNone, kAccMixed));
        else if (k == "sinceRare") nm.dex.sinceRare = static_cast<int>(clamp_i(d, 0, gacha::kPity));
        else if (k == "rng") { if (d >= 1 && d <= UINT32_MAX) nm.dex.rng = static_cast<uint32_t>(d); }
        else if (k == "boughtExpand") ng.boughtExpand = static_cast<int>(clamp_i(d, 0, econ::kMaxExpand));
        else if (k == "boughtAdopt") ng.boughtAdopt = static_cast<int>(clamp_i(d, 0, econ::kMaxAdopt));
        else if (k == "owned") ng.owned = static_cast<uint8_t>(clamp_i(d, 0, 255));
        else if (k == "nightSec") e.nightSec = d > 0 ? (d < kNightOwlSec ? d : kNightOwlSec) : 0;
        else if (k == "pets") e.pets = static_cast<int>(clamp_i(d, 0, 1000000000));
        // 비트라 자르지 않는다 — 0 이면 다시 판정된다
        else if (k == "achDone") e.achDone = (d >= 0 && d <= UINT32_MAX) ? static_cast<uint32_t>(d) : 0;
        // minuteDew 는 안 남겨 재시작하면 분당 상한이 새로 시작된다 — 1회 최대 6개라 둔다. 버섯 쿨다운도 같다 — 1회 +1
        return true;
    });
    if (!ok) return false;
    // 배치 검증: 가진 장식만, 종류마다 한 칸, 지금 정원 폭 안에서만
    for (int c = 0; c < ng.cells(); ++c)
        if (placed[c] >= 0 && !ng.is_placed(placed[c]) && ng.has_decor(placed[c])) ng.placed[c] = static_cast<int8_t>(placed[c]);
    for (int i = 0; i < econ::kUpgCount; ++i) e.upg[i] = upg[i] < 0 ? 0 : (upg[i] > econ::kUpgMax[i] ? econ::kUpgMax[i] : upg[i]);
    if (!sawOwn) kit_grant_legacy(nm.kit, e.totalDew);
    if (!kit_theme_owned(nm.kit, nm.kit.theme)) nm.kit.theme = 0; // 안 가진 액세서리는 kit_acc_for 가 거른다
    for (int i = 0; i < gacha::kSpecies; ++i)
        nm.dex.stars[i] = static_cast<uint8_t>(stars[i] < 0 ? 0 : (stars[i] > gacha::kMaxStars ? gacha::kMaxStars : stars[i]));
    for (int& t : nm.togetherSec)
        if (t < 0) t = 0;
    for (int i = 0; i < econ::kMaxMosslings; ++i)
        if (moss[i] >= 0 && moss[i] < gacha::kSpecies) nm.species[i] = static_cast<int8_t>(moss[i]);
    eco = e;
    g = ng;
    m = nm;
    return true;
}

std::string settings_encode(const Settings& s) {
    char buf[128];
    int n = std::snprintf(buf, sizeof buf, "{\n\"scale\":%d,\n\"topmost\":%d,\n\"sound\":%d,\n\"stripX\":%d\n}\n", s.scale,
                          s.topmost ? 1 : 0, s.sound ? 1 : 0, s.stripX);
    return std::string(buf, static_cast<size_t>(n));
}

bool settings_decode(const std::string& text, Settings& s) {
    Settings t;
    const bool ok = parse_object(text, [&](const std::string& k, Parser& P) {
        double d;
        if (!P.num(&d)) return false;
        if (k == "scale") t.scale = static_cast<int>(clamp_i(d, 2, 4));
        else if (k == "topmost") t.topmost = d != 0;
        else if (k == "sound") t.sound = d != 0;
        else if (k == "stripX") t.stripX = static_cast<int>(clamp_i(d, -100000, 100000));
        return true;
    });
    if (ok) s = t;
    return ok;
}

SaveSlot save_slot(const wchar_t* name) {
    SaveSlot s;
    wchar_t appdata[MAX_PATH];
    const DWORD n = GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return s;
    std::wstring dir = std::wstring(appdata) + L"\\DeskMoss";
    if (!CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return s;
    s.path = dir + L"\\" + name;
    return s;
}

bool save_single_instance(const wchar_t* name) {
    // 핸들은 일부러 닫지 않는다 — 프로세스가 끝날 때 풀린다
    CreateMutexW(nullptr, FALSE, name);
    const DWORD err = GetLastError(); // 관리자 권한으로 켜진 게임이 있으면 접근 거부로 온다
    return err != ERROR_ALREADY_EXISTS && err != ERROR_ACCESS_DENIED;
}

Load slot_load_game(SaveSlot& s, econ::State& eco, Garden& g, MossState& m) {
    return load_slot(s, [&](const std::string& t) {
        double version = 0, dew = -1; // 이 둘이 없으면 우리가 쓴 파일이 아니다 → 깨진 것으로 보고 .bak 을 읽는다
        parse_object(t, [&](const std::string& k, Parser& P) {
            return k == "version" ? P.num(&version) : k == "dew" && P.num(&dew);
        });
        if (!(version >= 1) || !(dew >= 0) || !save_decode(t, eco, g, m)) return false;
        if (version > kSaveVersion) s.writable = false; // 새 버전이 쓴 파일을 덮어쓰면 여기서 모르는 진행이 사라진다
        return true;
    });
}
bool slot_store_game(const SaveSlot& s, const econ::State& eco, const Garden& g, const MossState& m) {
    return store_text(s, save_encode(eco, g, m));
}
Load slot_load_settings(SaveSlot& s, Settings& cfg) {
    return load_slot(s, [&](const std::string& t) { return settings_decode(t, cfg); });
}
bool slot_store_settings(const SaveSlot& s, const Settings& cfg) { return store_text(s, settings_encode(cfg)); }
