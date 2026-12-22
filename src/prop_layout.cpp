// 바닥 소품 배치: 오른쪽 고정 기준 소품 + 사이에 피는 꽃 (정원 폭·넓히기 연동)
#include "prop_layout.h"

#include <cstdint>
#include <cstring>

#include "art_internal.h"
#include "sprites.h"

namespace art {

int flower_density(int width) {
    if (width <= 64) return 0;
    if (width >= 320) return 100;
    return 20 + (width - 64) * 80 / 256;
}

int flower_unlock_width(Sprite kind) {
    switch (kind) {
    case FLOWER:
    case DAISY: return 64;
    case BUTTERCUP: return 96;
    case FORGET: return 144;
    case TULIP: return 192;
    case LAVENDER: return 240;
    default: return 0;
    }
}

int prop_width(Sprite kind) {
    const char* row = spr::TUFT_A[0];
    switch (kind) {
    case CLOVER: row = spr::CLOVER[0]; break;
    case PEBBLE: row = spr::PEBBLE[0]; break;
    case MUSH2: row = spr::MUSH2[0]; break;
    case FERN: row = spr::FERN[0]; break;
    case FLOWER: row = spr::FLOWER[0]; break;
    case DAISY: row = spr::DAISY[0]; break;
    case BUTTERCUP: row = spr::BUTTERCUP[0]; break;
    case FORGET: row = spr::FORGET[0]; break;
    case TULIP: row = spr::TULIP[0]; break;
    case LAVENDER: row = spr::LAVENDER[0]; break;
    default: break;
    }
    return static_cast<int>(std::strlen(row)) + 2;
}

std::vector<PropSpot> layout_props(int x0) {
    std::vector<PropSpot> base;
    int x = W - 9 - static_cast<int>(detail::hash(W, 31) % 4);
    int i = 0;
    while (x >= x0 + 9) {
        uint32_t h = detail::hash(x, 31);
        int r = static_cast<int>(h % 100);
        PropSpot pr{TUFT_A, x, false};
        if (r < 38) pr = {TUFT_A, x, true};               // 낮음 (4~5px)
        else if (r < 52) pr = {CLOVER, x, false};
        else if (r < 64) pr = {DAISY, x, false};          // 중간 (5~7px)
        else if (r < 72) pr = {PEBBLE, x, false};
        else if (r < 82) pr = {MUSH2, x, false};
        else if (r < 91) pr = {FLOWER, x, false};         // 중간 (8px)
        else pr = {FERN, x, false};                       // 높음 (11px)
        if (i == 2 && pr.kind != FERN) pr = {FERN, x, false}; // 좁은 정원에도 키 큰 것 하나
        base.push_back(pr);
        x -= 9 + static_cast<int>((h >> 8) % 9);          // 9~17px 간격
        ++i;
    }

    // 기본 소품 사이마다 꽃은 한 송이까지, 양옆 이끼가 1px 이상 보일 때만 핀다 (가장 넓을 때 이끼 윗면의 약 1/3 은 빈다).
    // 씨앗 값 2252·2254 은 여섯 꽃이 다 나오고 두 번 넓히면 한 송이 이상 꼭 늘어나는 조합을 찾아 고른 것
    static const Sprite kKinds[6] = {FLOWER, DAISY, BUTTERCUP, FORGET, TULIP, LAVENDER};
    int width = W - x0;
    int density = flower_density(width);
    std::vector<PropSpot> out;
    for (size_t k = 0; k + 1 < base.size(); ++k) {
        const int left = base[k + 1].x;
        uint32_t h = detail::hash(left, 2252);
        if (static_cast<int>(h % 100) >= density) continue;
        uint32_t pick = ((h >> 8) % 100 < 55) ? detail::hash(left / 40, 2254) : (h >> 16);
        Sprite kind = kKinds[pick % 6];
        if (width < flower_unlock_width(kind)) continue; // 잠긴 종은 빈칸 (다른 종으로 바꾸지 않음)
        const int from = left + prop_width(base[k + 1].kind);
        const int room = base[k].x - from - prop_width(kind);
        if (room < 2) continue;
        out.push_back(PropSpot{kind, from + room / 2, false});
    }
    out.insert(out.end(), base.begin(), base.end());
    return out;
}

} // namespace art
