# DeskMatrix firmware

ESP32-S3 firmware for a 64x64 HUB75 RGB LED matrix desk display: animated
clockfaces, Spotify now-playing, GIF screensaver, DND/BRB status screens
(tilt via IMU), web config UI and OTA updates. Overview: [README.md](README.md).

## Layout

- `firmware/DeskMatrix/` — the Arduino sketch (`DeskMatrix.ino`, `config.h`).
  - `*.cpp` at the sketch root: arduino-cli only compiles `.cpp` files
    directly in the sketch root, so implementations live here even when the
    header is under `screens/`, `services/` or `web/`.
  - `screens/` headers; `screens/clockfaces/<name>/` clockface headers + assets.
  - `lib/` vendored Clockwise engine (`cw-gfx-engine`, `cw-commons`).
  - `secrets.h` is git-ignored; `secrets.h.example` is the template.
- `emulator/` — SDL2 desktop emulator (macOS only), see [emulator/README.md](emulator/README.md).
- `tests/native/` — host-side unit tests (`run_tests.sh`, macOS paths hard-coded).
- `tools/` — `spotify_bootstrap.py` and its test.
- `docs/` — [BUILDING.md](docs/BUILDING.md); `docs/superpowers/` holds specs and plans.
- `.github/workflows/build.yml` — the "Build Firmware" CI.

## Build and test

- Setup (libraries, secrets): [SETUP.md](SETUP.md). Build/flash: [docs/BUILDING.md](docs/BUILDING.md).
- Compile with the exact CI flags: `/build` (see `.claude/commands/build.md`).
- CI runs only when `firmware/**` or the workflow changes.
- Native tests: `tests/native/run_tests.sh` (macOS toolchain + ArduinoJson in `~/Documents/Arduino/libraries`).
- Emulator: `cmake -B emulator/build -S emulator`, see its README. macOS only.
- There is no display hardware in cloud sessions: never claim something looks
  or behaves right on the device.

## Conventions seen in the code

- Draw through `Adafruit_GFX*`; clockfaces implement `IClockface`
  (`setup(CWDateTime*)`, `update()`) and draw onto the shared off-screen
  canvas in `ClockScreen.cpp`, because the panel is double-buffered.
- Big buffers and decoders go in PSRAM via `heap_caps_malloc(..., MALLOC_CAP_SPIRAM)`.
- `loop()` must not block; screens pace themselves with `millis()`.
- Per-file `colorRGB565` helpers in an anonymous namespace; comments explain
  *why* (hardware findings), not what.
- Clockface names are strings (`"mario"`, `"words"`, ...) in `ClockScreen.cpp`,
  the `ConfigServer.cpp` dropdown and the emulator.

## Hard rules

- Never create or commit `secrets.h`, `.env*`, passwords, tokens or Wi-Fi details.
- Never push to `main`; never merge, tag or release.
- Do not edit `.github/` (hooks in `.claude/settings.json` block it).
- Do not claim hardware behaviour was verified.

## Claude Code setup

Subagents `firmware-reviewer`, `build-debugger`; commands `/build`, `/review`;
skills `add-clockface`, `add-screen`; hooks in `.claude/hooks/`.
