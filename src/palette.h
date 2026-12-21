#pragma once
#include "raylib.h"
#include <ctime>

namespace DeskMoss {

// 16-color palette for 4-bit index sprites
struct Palette {
    Color colors[16];
};

// Day Palette (Soft nature green and earthy tones)
inline Palette GetDayPalette() {
    Palette p;
    p.colors[0] = { 0, 0, 0, 0 };        // 0: Transparent
    p.colors[1] = { 34, 40, 34, 255 };    // 1: Dark outline / shadow
    p.colors[2] = { 62, 82, 53, 255 };    // 2: Dark moss green
    p.colors[3] = { 97, 128, 77, 255 };   // 3: Medium moss green
    p.colors[4] = { 142, 179, 102, 255 }; // 4: Light leaf green
    p.colors[5] = { 190, 222, 138, 255 }; // 5: Highlight bright green
    p.colors[6] = { 80, 56, 40, 255 };    // 6: Deep soil brown
    p.colors[7] = { 128, 92, 62, 255 };   // 7: Wood / dirt brown
    p.colors[8] = { 184, 140, 95, 255 };  // 8: Light wood / sand
    p.colors[9] = { 90, 110, 125, 255 };  // 9: Slate stone gray
    p.colors[10] = { 145, 170, 185, 255 };// a: Light pebble blue-gray
    p.colors[11] = { 120, 200, 240, 255 };// b: Dew shimmer light blue
    p.colors[12] = { 210, 245, 255, 255 };// c: Dew sparkle white-blue
    p.colors[13] = { 245, 210, 80, 255 }; // d: Warm lantern glow / gold
    p.colors[14] = { 235, 95, 115, 255 }; // e: Petting heart pink-red
    p.colors[15] = { 250, 250, 245, 255 };// f: Soft cream white
    return p;
}

// Night Palette (Cool ambient moonlight & glowing accents)
inline Palette GetNightPalette() {
    Palette p;
    p.colors[0] = { 0, 0, 0, 0 };        // 0: Transparent
    p.colors[1] = { 16, 20, 28, 255 };    // 1: Deep night shadow
    p.colors[2] = { 32, 44, 48, 255 };    // 2: Dark night moss
    p.colors[3] = { 46, 68, 72, 255 };    // 3: Dim teal moss
    p.colors[4] = { 70, 105, 100, 255 };  // 4: Moonlight muted green
    p.colors[5] = { 105, 145, 135, 255 }; // 5: Soft silver green
    p.colors[6] = { 35, 30, 42, 255 };    // 6: Night soil
    p.colors[7] = { 55, 50, 68, 255 };    // 7: Night wood
    p.colors[8] = { 85, 80, 102, 255 };   // 8: Muted bark
    p.colors[9] = { 48, 58, 78, 255 };    // 9: Night stone
    p.colors[10] = { 78, 92, 118, 255 };  // a: Moonlit stone
    p.colors[11] = { 100, 185, 245, 255 };// b: Glowing dew cyan
    p.colors[12] = { 190, 240, 255, 255 };// c: Dew pure bright cyan
    p.colors[13] = { 255, 215, 75, 255 }; // d: Bright warm lantern (glows!)
    p.colors[14] = { 210, 75, 105, 255 }; // e: Soft night heart
    p.colors[15] = { 220, 230, 245, 255 };// f: Moonlit pale white
    return p;
}

inline bool IsNightTime() {
    time_t now = time(nullptr);
    tm localTm;
#if defined(_WIN32)
    localtime_s(&localTm, &now);
#else
    localtime_r(&now, &localTm);
#endif
    // Night is 19:00 to 06:00
    return (localTm.tm_hour >= 19 || localTm.tm_hour < 6);
}

inline Palette GetCurrentPalette() {
    return IsNightTime() ? GetNightPalette() : GetDayPalette();
}

} // namespace DeskMoss
