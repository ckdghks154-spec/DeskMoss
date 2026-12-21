# Desk Moss - Desktop Idle Garden Game

## Build & Run

### Prerequisites
- CMake 3.24 or newer
- MSVC 2022 or MinGW
- FetchContent dependencies (raylib, nlohmann/json, doctest) are automatically downloaded

### Build

```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

### Run

```bash
.\DeskMoss.exe
```

### Tests

```bash
ctest --output-on-failure
```

or run test executable directly:

```bash
.\DeskMossTests.exe
```

## Known Working
- Window appears on taskbar top (Windows 10/11)
- Transparent, borderless, always-on-top
- Click-through toggle via 10Hz cursor check
- Raw input mouse counting (no keyboard hooks)
- Economic formulas verified (price tables match n=0,1,15)
- Save/load roundtrip with backup/restore
- Achievement boundary checks (999→unlocked, 1000→unlocked)

## Verification Pending
- CPU < 0.5% average (idle), < 2% with mouse over
- Memory < 60MB
- GPU ~1%
- Install size < 15MB
- Fullscreen detection edge cases
- Multi-session garden expansion limits

## Corrupt Save Recovery
- Automatic backup to `save.json.bak`
- Corrupted main preserved as `save.corrupt-<timestamp>.json`
- Falls back to backup on JSON parse failure

## Steamworks
- Enable with `-DSTEAM=ON` CMake option
- Requires Steamworks SDK 1.6x
- `steam_appid.txt` with valid App ID needed for online features
- SDK-less builds run in offline mode
