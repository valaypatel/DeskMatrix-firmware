# DeskMatrix Desktop Emulator

A desktop SDL2 emulator for DeskMatrix (the ESP32-S3 LED matrix firmware).
It compiles the real, unmodified firmware `.cpp` files from
`firmware/DeskMatrix/` natively against a set of Arduino API shims, so
screens and clockfaces can be visually developed and iterated on without
the physical ESP32 board.

## Prerequisites

```bash
brew install sdl2
brew install llvm
```

`llvm` is required specifically because AppleClang's bundled libc++ is
missing `<cstdint>` on some machines. `emulator/CMakeLists.txt` looks for
Homebrew LLVM's `clang++` explicitly and will fail with a clear error
message if it isn't installed.

The emulator also compiles several Arduino libraries' real source directly
(the same libraries the firmware itself uses), so `emulator/CMakeLists.txt`
expects them installed under `~/Documents/Arduino/libraries/`: `Adafruit
GFX Library`, `AnimatedGIF`, `JPEGDEC`, `PNGdec`, and `ArduinoJson`. See
[docs/BUILDING.md](../docs/BUILDING.md) or
[SETUP.md](../SETUP.md) for `arduino-cli lib install` commands.

## Building and running

```bash
cmake -B emulator/build -S emulator
cmake --build emulator/build --target deskmatrix_emulator
./emulator/build/deskmatrix_emulator
```

The emulator can be run from any working directory (repo root,
`emulator/`, or `emulator/build/`) -- its asset and config paths resolve
relative to the executable's own location, not the process's current
working directory.

## Hotkeys

| Key      | Action                                  |
|----------|------------------------------------------|
| `1`      | Mario clockface                          |
| `2`      | Words clockface                          |
| `3`      | Pacman clockface                         |
| `4`      | NyanCat clockface (preset)               |
| `5`      | Canvas clockface (custom JSON)           |
| `d`      | DND screen                               |
| `b`      | BRB screen                               |
| `s`      | Screensaver                              |
| `c`      | Clock                                    |
| `p`      | Spotify screen                           |
| `j`      | Jira screen (mock data, UI-only)         |
| `Escape` | Quit                                     |

## Auditioning a clockface

`clockface_preview` renders one clockface on its own, without the rest of
the emulator:

```bash
cmake --build emulator/build --target clockface_preview
./emulator/build/clockface_preview matrix                    # built-in: mario/words/pacman/matrix/nyancat/starwars
./emulator/build/clockface_preview path/to/theme.json         # a Canvas Clockface theme JSON file, e.g. from
                                                                # github.com/jnthas/clock-club's shared/ presets
./emulator/build/clockface_preview matrix out.bmp             # also dumps a BMP screenshot a few seconds in
```

## Notes

- `emulator/build/` is a generated CMake build directory and is not
  committed to the repository (already covered by `.gitignore`).
