#pragma once
// 효과음 — 기본값은 꺼짐 (기획안 5.6). 켤 때만 오디오 장치를 지연 초기화한다
// (선행조사: InitAudioDevice 를 미리 부르면 오디오 버퍼·스레드로 수 MB 를 더 쓴다).
namespace sound {
void set_enabled(bool on); // 켜면 오디오 장치를 준비한다
bool enabled();
void play_pick();          // 이슬을 주울 때 '똑' (켜져 있을 때만)
void shutdown();
} // namespace sound
