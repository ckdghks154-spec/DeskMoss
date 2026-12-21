#include "sound.h"

#include <cmath>
#include <cstdlib>

#include "raylib.h"

namespace sound {
namespace {
bool gOn = false;
bool gReady = false;
Sound gPick{};

// 0.05초 사인파 '똑' 을 코드로 만든다 (외부 사운드 파일 없음, 기획안 5.6)
void ensure() {
    if (gReady) return;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;

    const int rate = 44100;
    const int frames = static_cast<int>(rate * 0.05f);
    short* data = static_cast<short*>(std::malloc(sizeof(short) * frames));
    if (!data) return;
    const double twoPi = 6.283185307179586;
    for (int i = 0; i < frames; ++i) {
        double t = static_cast<double>(i) / rate;
        double env = 1.0 - static_cast<double>(i) / frames; // 끝에서 부드럽게 줄어 클릭음 방지
        double v = std::sin(twoPi * 1200.0 * t) * env * 0.35;
        data[i] = static_cast<short>(v * 32767.0);
    }
    Wave w{};
    w.frameCount = static_cast<unsigned int>(frames);
    w.sampleRate = static_cast<unsigned int>(rate);
    w.sampleSize = 16;
    w.channels = 1;
    w.data = data;
    gPick = LoadSoundFromWave(w);
    UnloadWave(w); // w.data 해제 (LoadSoundFromWave 가 샘플을 복사한 뒤)
    gReady = IsSoundValid(gPick);
    if (gReady) SetSoundVolume(gPick, 0.6f);
}
} // namespace

void set_enabled(bool on) {
    gOn = on;
    if (on) ensure();
}

bool enabled() { return gOn; }

void play_pick() {
    if (!gOn) return;
    ensure();
    if (gReady) PlaySound(gPick);
}

void shutdown() {
    if (gReady) {
        UnloadSound(gPick);
        gPick = Sound{};
        gReady = false;
    }
    if (IsAudioDeviceReady()) CloseAudioDevice();
}
} // namespace sound
