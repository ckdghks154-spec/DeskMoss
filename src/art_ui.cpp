// 숫자·상점 UI 그리기 (art.cpp 가 400줄 제한에 닿아 분리, 2026-12-22). 클릭 마스크는 detail::mask().
// 숫자 글꼴은 처음 쓸 때 굽고, 낮·밤이 바뀔 때만 다시 올린다 (art_kit.cpp 와 같은 방식).
#include <initializer_list>

#include "art.h"
#include "art_internal.h"
#include "palette.h"
#include "sprites.h"

namespace art {
using namespace detail;
namespace {
Pix bakeDigit(const char* bits) {
    Pix p;
    p.w = 3;
    p.h = 5;
    p.px.assign(p.w * p.h, kClear);
    for (int i = 0; i < 15; ++i)
        if (bits[i] == '1') p.px[i] = pal::ui; // 판 위에 그리므로 외곽선 없음 (Q7)
    return p;
}

Spr gDigits[10];
Spr gMax[3];
Spr gNew[3];
bool gBaked = false, gUploaded = false, gUploadedNight = false;

void ensure() {
    if (!gBaked) {
        for (int d = 0; d < 10; ++d) gDigits[d].pix = bakeDigit(spr::DIGITS[d]);
        for (int d = 0; d < 3; ++d) gMax[d].pix = bakeDigit(spr::MAX_GLYPHS[d]);
        for (int d = 0; d < 3; ++d) gNew[d].pix = bakeDigit(spr::NEW_GLYPHS[d]);
        gBaked = true;
    }
    if (gUploaded && gUploadedNight == night()) return;
    for (Spr* arr : {gDigits, gMax, gNew}) {
        const int n = arr == gDigits ? 10 : 3;
        for (int i = 0; i < n; ++i) {
            if (gUploaded) unload(arr[i]);
            arr[i].tex = upload_ui(arr[i].pix);
        }
    }
    gUploaded = true;
    gUploadedNight = night();
}
} // namespace

void draw_number(long long n, int x, int y, bool dim) {
    ensure();
    if (n < 0) n = 0;
    char buf[24];
    int len = 0;
    do { buf[len++] = static_cast<char>('0' + n % 10); n /= 10; } while (n && len < 20);
    for (int i = 0; i < len; ++i) blit(gDigits[buf[len - 1 - i] - '0'], x + i * 4, y, false, dim ? pal::priceNo : WHITE);
}

void draw_new(int x, int y) {
    ensure();
    for (int i = 0; i < 3; ++i) blit(gNew[i], x + i * 4, y, false);
}

void draw_max(int x, int y) {
    ensure();
    for (int i = 0; i < 3; ++i) blit(gMax[i], x + i * 4, y, false, pal::check);
}

void draw_dew_counter(long long dew, long long stardust, int x) {
    // 받침 판 (Q7): 모서리를 깎은 어두운 판 위에 아이콘 + 숫자. 별가루가 있으면 같은 판에 이어서 별 + 개수
    auto digits = [](long long v) { int n = 1; for (; v >= 10; v /= 10) ++n; return n; };
    const int dw = 10 + digits(dew) * 4 + 1, sw = stardust > 0 ? 9 + digits(stardust) * 4 : 0;
    if (x < 0) x = garden_x0() + 2;
    int y = 1, h = 9;
    draw_plate(x, y, dw + sw, h, PLATE_COUNTER);
    draw(DEW, x + 1, y + 1);
    draw_number(dew, x + 8, y + 2);
    if (stardust <= 0) return;
    const int sx = x + dw + 2, sy = y + 4; // 작은 별 (5칸 십자) — 별가루
    DrawPixel(sx, sy, pal::coinHi);
    DrawPixel(sx - 1, sy, pal::coin); DrawPixel(sx + 1, sy, pal::coin); DrawPixel(sx, sy - 1, pal::coin); DrawPixel(sx, sy + 1, pal::coin);
    draw_number(stardust, sx + 4, y + 2);
}

void draw_plate(int x, int y, int w, int h, Plate kind) {
    struct Look { Color edge, fill, shade; };
    static const Look kLook[PLATE_COUNT] = {
        {pal::panelLine, pal::panelBg, pal::panelBg},       {pal::panelEdge, pal::panel, pal::panel},
        {pal::cellEdge, pal::cell, pal::cellSh},            {pal::check, pal::cellOk, pal::cellOkSh},
        {pal::cellNoEdge, pal::cellNo, pal::cellNoSh},      {pal::panelLine, pal::cell, pal::cellSh},
        {pal::check, pal::cellOk, pal::cellOkSh},           {pal::panelBar, pal::panelBar, pal::panelBar},
    };
    const Look& l = kLook[kind];
    // raylib 의 DrawRectangleLines 는 확대 캔버스에서 모서리가 1px 어긋난다 → 채운 사각형만으로 그린다
    DrawRectangle(x + 1, y, w - 2, h, l.edge);
    DrawRectangle(x, y + 1, w, h - 2, l.edge);
    DrawRectangle(x + 1, y + 1, w - 2, h - 2, l.fill);
    DrawRectangle(x + 1, y + h - 2, w - 2, 1, l.shade);
    if (!mask()) return;
    for (int Y = y; Y < y + h; ++Y)
        for (int X = x; X < x + w; ++X)
            if (X >= 0 && Y >= 0 && X < W && Y < H) mask()[Y * W + X] = 1;
}

void draw_placement_cursor(int cellX, int tick, bool ok) {
    Color fill = ok ? pal::check : pal::heart;
    Color c = (tick % 8 < 4) ? pal::ui : fill;
    fill.a = 36;
    DrawRectangle(cellX, 6, 16, 41, fill);
    DrawRectangle(cellX, 6, 16, 1, c);
    DrawRectangle(cellX, 46, 16, 1, c);
    DrawRectangle(cellX, 7, 1, 39, c);
    DrawRectangle(cellX + 15, 7, 1, 39, c);
    if (!mask()) return;
    if (cellX < 0 || cellX + 16 > W) return;
    for (int Y = 6; Y < H; ++Y)
        for (int X = cellX; X < cellX + 16; ++X) mask()[Y * W + X] = 1;
}

void detail::ui_unload() {
    if (!gUploaded) return;
    for (Spr& s : gDigits) unload(s);
    for (Spr& s : gMax) unload(s);
    for (Spr& s : gNew) unload(s);
    gUploaded = false;
}
} // namespace art
