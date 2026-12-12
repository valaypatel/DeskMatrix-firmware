---
name: add-clockface
description: Add a new built-in clockface to DeskMatrix (class, ClockScreen wiring, web dropdown, emulator, docs). Use when asked to create or add a clock face/theme.
---

# Add a clockface

Modelled on the Matrix clockface (`MatrixClockface`), the simplest one: it
draws directly with Adafruit_GFX and does not use the cw-gfx-engine. For a
sprite-based one, read the Mario files instead. Replace `Foo`/`foo` below.
Canvas JSON themes need no code (users paste them in the web UI).

## Firmware (`firmware/DeskMatrix/`)

1. `screens/clockfaces/foo/Clockface.h`: `class FooClockface : public
   IClockface` with `explicit FooClockface(Adafruit_GFX*)`,
   `void setup(CWDateTime*) override`, `void update() override`
   (see `screens/clockfaces/matrix/Clockface.h`; interface in
   `lib/cw-commons/IClockface.h`). Assets go in `.../foo/gfx/`.
2. `FooClockface.cpp` **at the sketch root**, not under `screens/`: arduino-cli
   only compiles root-level `.cpp` files. Draw only onto the `Adafruit_GFX*`
   you were given (it is `g_canvas` in `ClockScreen.cpp`, a persistent
   off-screen canvas; never touch `dma_display` here). Pace animation with
   `millis()`; never `delay()`. Put any large buffer in PSRAM
   (`heap_caps_malloc(..., MALLOC_CAP_SPIRAM)`). Free everything in a
   destructor (the base destructor is virtual).
3. `ClockScreen.cpp`: `#include` the header; add `"foo"` to the name check in
   `loadClockFace()` (otherwise it resolves to mario); add an `else if
   (resolved == "foo") { g_activeClockface = new FooClockface(&g_canvas); }`
   branch.
4. `ConfigServer.cpp`: add `<option value="foo">Foo</option>` to the
   `clockFace` `<select>`.
5. `ConfigModel.h`: update the comment on `clockFace` listing valid names.
   `ConfigModel.cpp` does not validate the name, so no code change there.
6. Update the comment in `screens/ClockScreen.h` if it lists names.

## Emulator (`emulator/`)

7. `CMakeLists.txt`: add `${DESKMATRIX_DIR}/FooClockface.cpp` to **both**
   `deskmatrix_emulator` and `clockface_preview` source lists (next to
   `MatrixClockface.cpp`).
8. `main.cpp`: add a `case SDLK_7:` line like the `SDLK_6` Matrix one, and
   the key to the "Keys:" banner.
9. `clockface_preview.cpp`: add `"foo"` to `kBuiltinNames` and its header comment.
10. `emulator/README.md`: hotkey table and the preview example list.

## Docs

11. `README.md`: the feature bullet, the "Clock Face" setting list, and the
    project-structure comment if relevant.

## Verify

- Run `/build` (or let the Build Firmware CI run on the PR).
- Run `/review`.
- The emulator is macOS-only; if you cannot run it, say so. Never claim the
  clockface looks right on the panel.
