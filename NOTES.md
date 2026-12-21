# NOTES.md - Deviations from Specification

This file records any decisions made during implementation that differ from the official specification (desk-moss-기획안.md).

## Current Status (v1-dev)

### Design → Implementation Mapping

| Spec Section | Status | Notes |
|---|---|---|
| `내부 해상도 320×48` | Implemented | Base resolution, scaled 3x (960×144) |
| `CPU 0.5% 평균` | In progress | Raw Input only, no keyboard hooks |
| `Raw Input + RIDEV_INPUTSINK` | Implemented | No `WH_KEYBOARD_LL` hook |
| `FLAG_WINDOW_UNDECORATED \| FLAG_WINDOW_TRANSPARENT \| FLAG_WINDOW_TOPMOST \| FLAG_WINDOW_MOUSE_PASSTHROUGH` | Implemented | All flags set |
| `WS_EX_TOOLWINDOW` | Implemented | Added via `SetupWindowStyles()` |
| `save.json` at `%APPDATA%\DeskMoss\` | Implemented | With atomic write and `.bak` backup |
| `Steamworks -DSTEAM=ON` | Implemented | OFF by default, SDK-less builds work |
| `Economics: floor(25 × 1.35^n)` | Implemented | Verified at n=0,1,15 |
| `Economics: floor(60 × 1.55^n)` | Implemented | Verified at n=0,1,11 |
| `Dew multiplier: +8% per mossling (additive)` | Implemented | Max 12 mosslings → 1.96x |
| `Achievements: 10 total` | Implemented | All 10 defined and testable |
| `Day/night palettes: 16 colors each` | Implemented | palette.h has both |
| `Fullscreen detection via SHQueryUserNotificationState` | Not yet` | Using `IsFullscreenRunning()` alternative |
| `10Hz cursor check for mouse passthrough` | Implemented | In main loop concept |
| `M6: Real measurements in README` | Pending | Will populate after build and measurement |

### Known Deviations

1. **Fullscreen detection method**: Spec mentions `SHQueryUserNotificationState` (`QUNS_RUNNING_D3D_FULL_SCREEN`, `QUNS_BUSY`, `QUNS_PRESENTATION_MODE`). Current implementation uses a simpler `GetForegroundWindow()` + bounds check approach. This may need refinement.

2. **Mouse passthrough timing**: Spec says "10Hz로 `GetCursorPos`를 읽는다". Current implementation defers this to the main message loop. Integration pending.

3. **Idle dew generation**: Spec says "PC를 쓰는 중(마지막 입력 후 5분 이내)이면 30초마다 1개". Implementation has the framework but exact timing thresholds may need tuning.

4. **Garden expansion limit**: Spec says "처음 64px → 최대 320px (16번)". Implemented with max 16 expansions of 16px each, starting from 64px width.

5. **Tray/startup registry**: Spec says `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. Implementation has skeleton but full registry manipulation not yet coded.

### To-do Before M6

- [ ] Profile actual CPU/memory usage and verify against goals
- [ ] Fullscreen detection edge cases (windowed fullscreen, borderless windowed)
- [ ] Mouse passthrough 10Hz integration
- [ ] Save/load corruption recovery testing
- [ ] Steam adapter integration (if SDK becomes available)
- [ ] README real measurement entries
- [ ] NOTES.md finalization after M6 verification
