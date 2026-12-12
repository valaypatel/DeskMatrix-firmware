---
name: add-screen
description: Add a new full-screen display (like DND, BRB or Spotify) to DeskMatrix and wire it into the main loop and emulator. Use when asked to add a screen or status page.
---

# Add a screen

Modelled on the BRB screen (`screens/BrbScreen.h`, `BrbScreen.cpp`), the
simplest one. Replace `Foo`. A *clockface* is a different thing: use
`add-clockface` for that.

## Firmware (`firmware/DeskMatrix/`)

1. `screens/FooScreen.h`: `#pragma once`, `#include <Adafruit_GFX.h>`, and
   `void drawFooScreen(Adafruit_GFX* display);`. Add a comment per function
   saying whether it flips the buffer itself (BRB/DND do not; the
   screensaver, clock and Spotify screens do).
2. `FooScreen.cpp` **at the sketch root** (arduino-cli only compiles root
   `.cpp` files), `#include "screens/FooScreen.h"`. Local `colorRGB565`
   helper in an anonymous namespace, as in `BrbScreen.cpp`. Draw only through
   the `Adafruit_GFX*`; no `delay()`; large buffers in PSRAM
   (`heap_caps_malloc(..., MALLOC_CAP_SPIRAM)`).
3. If it is triggered by a mode, add a value to `enum class ScreenMode` in
   `ScreenStateMachine.h` plus its transition method(s) (existing ones keep
   DND/BRB priority), and a unit test in `tests/native/test_state_machine.cpp`.
4. `DeskMatrix.ino`: `#include "screens/FooScreen.h"` and handle the mode in
   `loop()`: static screens render at most once per second then
   `dma_display->flipDMABuffer()` (see the `switch (stateMachine.mode())`
   at the end); animated screens pace themselves and flip when they draw
   (see the DND and SCREENSAVER branches).

## Emulator (`emulator/`)

5. `CMakeLists.txt`: add `${DESKMATRIX_DIR}/FooScreen.cpp` to the
   `deskmatrix_emulator` source list (next to `BrbScreen.cpp`;
   `clockface_preview` does not list the status screens).
6. `main.cpp`: add `Foo` to `enum class Scene`, a hotkey `case`, and a
   `case Scene::Foo:` in the render switch. If your draw function does not
   present itself, call `presentFrame(&panel)` after it, like Dnd/Brb.
7. `emulator/README.md`: hotkey table.

## Docs

8. `README.md`: features / project structure if user-visible.

## Verify

- `/build` (or the Build Firmware CI on the PR), then `/review`.
- `tests/native/run_tests.sh` if you touched the state machine (macOS-only
  paths; say so if it cannot run).
- Never claim it looks or behaves right on the device.
