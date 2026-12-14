# Ishidatami - Local development

How to build, test and run Ishidatami locally. The commands assume the project
has a `CMakeLists.txt` (see [architecture.md](architecture.md) for the planned layout).

## Quick start (this repo only)

Clone only this repo. Dependencies are fetched automatically (see
[Dependencies](#dependencies)); no sibling checkout is needed.

```powershell
git clone https://github.com/Skpow1234/Ishidatami.git
cd Ishidatami
```

Native Windows with gcc (MinGW-w64):

```powershell
cmake -S . -B build-win -G "MinGW Makefiles"
cmake --build build-win
ctest --test-dir build-win -L unit --output-on-failure
```

Native Windows with MSVC (from "Developer PowerShell for VS"):

```powershell
cmake -S . -B build-msvc
cmake --build build-msvc --config Debug
ctest --test-dir build-msvc -C Debug -L unit --output-on-failure
```

Podman (Linux, gcc):

```powershell
podman build -t ishidatami-dev -f Containerfile .
podman run --rm -it -v "${PWD}:/work/Ishidatami" -w /work/Ishidatami ishidatami-dev bash

# inside the container
cmake -S . -B build-linux -G Ninja
cmake --build build-linux
ctest --test-dir build-linux -L unit --output-on-failure
ctest --test-dir build-linux -L integration --output-on-failure
```

Use a separate build folder per environment (`build-win`, `build-linux`,
`build-msvc`) so CMake caches do not clash.

---

## Dependencies

The authoritative list (kind, minimum version, what it is used for) is in
[relations.md](relations.md#requires). Ishidatami requires Chakai and Irodori, both
`hard` and linked in `core`.

They are resolved with CMake `FetchContent` by git **tag**, declared in
`cmake/Dependencies.cmake`, one CACHE variable per dependency (`CHAKAI_TAG`,
`IRODORI_TAG`):

```cmake
# cmake/Dependencies.cmake
include(FetchContent)

# Irodori first: FetchContent keeps the FIRST declaration of a name, and Chakai's own
# Dependencies.cmake declares Irodori (and Kuchi) too. Ishidatami's pin wins this way.
set(IRODORI_TAG "v0.2.0" CACHE STRING "Irodori git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(irodori
  GIT_REPOSITORY https://github.com/Skpow1234/Irodori.git
  GIT_TAG        ${IRODORI_TAG})
FetchContent_MakeAvailable(irodori) # provides Irodori::irodori

set(CHAKAI_TAG "v0.2.0" CACHE STRING "Chakai git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(chakai
  GIT_REPOSITORY https://github.com/Skpow1234/Chakai.git
  GIT_TAG        ${CHAKAI_TAG})
FetchContent_MakeAvailable(chakai)  # provides Chakai::chakai (Kuchi comes in through Chakai)
```

- **Shared Irodori.** Because Irodori is made available before Chakai, Ishidatami's
  `IRODORI_TAG` decides which Irodori both libraries link, and Chakai's own pin is
  ignored. Keep `IRODORI_TAG` at (or above) the tag Chakai was released with. Kuchi is
  fetched by Chakai's pin (`KUCHI_TAG` can still be set on the command line).
- **Bootstrap rule:** until the first tag of a dependency exists, the default pin is
  `main`. This is temporary; switch the default to the tag as soon as it exists. Both
  pins exist now: `IRODORI_TAG` is `v0.2.0` (truncate / pad / fit and colour degrading, needed since Ishidatami v0.2.1; v0.1.0 and v0.2.0 of Ishidatami were built against Irodori v0.1.0) and `CHAKAI_TAG` is `v0.2.0` (Chakai v0.2.0 is
  tagged; it adds tick commands, batch, the colour-level mapping and styled view helpers).
  Input and viewport (M1) and the spinner (M2, tick commands) are built against Chakai v0.2.0; list and confirm alone would
  also build against v0.1.0. Chakai v0.2.0 itself declares Irodori v0.1.0; Ishidatami's pin wins
  (declared first), which works because Irodori v0.2.0 only adds API.
- **Optional dependencies:** there are none today. If added, each would be a separate
  optional target behind `ISHIDATAMI_WITH_<DEP>` (default OFF) and fetched only when ON;
  the core never requires them.
- Todomari, Ryouiki and Kuchi are **not** dependencies (Kuchi is only reached through
  Chakai at integration time).

---

## Working on several repos at once

Use this only when you change an upstream (Chakai, Irodori) and Ishidatami together.
Override the fetched dependency with a local checkout using CMake's built-in flag, no
custom code:

```powershell
# native (repos checked out side by side)
cmake -S . -B build-win -G "MinGW Makefiles" `
  -DFETCHCONTENT_SOURCE_DIR_CHAKAI=../Chakai `
  -DFETCHCONTENT_SOURCE_DIR_IRODORI=../Irodori
```

Inside Podman, mount the folder that contains the checkouts and point at `/work/<Name>`:

```powershell
podman run --rm -it -v "$((Resolve-Path ..).Path):/work" -w /work/Ishidatami ishidatami-dev bash

# inside the container
cmake -S . -B build-linux -G Ninja -DFETCHCONTENT_SOURCE_DIR_CHAKAI=/work/Chakai -DFETCHCONTENT_SOURCE_DIR_IRODORI=/work/Irodori
```

Offline: add `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` together with the overrides.

Keep personal overrides in `CMakeUserPresets.json` (gitignored):

```json
{
  "version": 3,
  "configurePresets": [
    {
      "name": "local-dev",
      "inherits": "default",
      "cacheVariables": {
        "FETCHCONTENT_SOURCE_DIR_CHAKAI": "../Chakai",
        "FETCHCONTENT_SOURCE_DIR_IRODORI": "../Irodori"
      }
    }
  ]
}
```

(`inherits` assumes a preset named `default` in a future `CMakePresets.json`; drop that
line if none exists.)

**Release flow:** tag the upstream first -> bump `CHAKAI_TAG` / `IRODORI_TAG` here ->
run the integration tests (`ctest -L integration`) -> in the release change bump
`project(VERSION)` and `ISHIDATAMI_VERSION_*` together and turn `## [Unreleased]` in the
changelog into the version section -> tag Ishidatami.

The `Foundation/` folder is only a local convenience for working on several repos at
once. Nothing in this repo requires it.

---

## Standalone mode

After cloning only this repo and running cmake, `ctest -L unit` passes. Upstream
**headers** (Chakai message types, Irodori) come from the pinned tags; fakes replace
only upstream **behavior**, never upstream headers.

| CTest label | What it covers | Needs |
|-------------|----------------|-------|
| `unit` | List and confirm (M0), input and viewport (M1), progress and spinner (M2) as pure `update` / `view` functions: scripted messages in, state / events checked, rendered output compared with goldens at `IRODORI_COLOR_NONE` and styled levels, multibyte cases included. Files: `test_list_update`, `test_list_view`, `test_confirm_update`, `test_confirm_view`, `test_input_update`, `test_input_view`, `test_viewport_update`, `test_viewport_view`, `test_clip` (clipping checked across the widgets), `test_fit` (the Irodori truncate / fit cut: ellipsis, wide characters, combining marks, ZWJ / skin-tone / flag clusters, rows compared with `irodori_fit` called directly), `test_degrade` (colours degraded at 16 / 256 colours through every widget), `test_golden`, `test_version`, and from M2 `test_progress_state`, `test_progress_view` (rounding, every width, percent label, styles per level), `test_spinner_update` (own tick id, other ids ignored, stop, wrap-around, a model of Chakai's pending-tick table for the leak check, driven with `tick:<id>` tokens), `test_spinner_view`, `test_compose` (the five widgets side by side in one loop: focus handoff, regions), plus 9 script tests of the zero-VT check (`example_settings_all.no_raw_vt` and 8 `check_no_raw_vt.detects_*` cases that must fail on a sample escape; `cmake -P`, so they also run on Windows) (287 cases, one CTest entry per case). The helper `tests/view_check.h` parses the rows a view wrote | No terminal, no network at run time; `chakai_fake`; real Irodori (it is pure) |
| `integration` | The `settings_screen` example (list + confirm, M0), the `notes_screen` example (input + viewport, M1) and the `settings_all` example (all widgets, M2) running as real Chakai programs inside a pseudo-terminal that `test_settings_pty` (`pick_yes`, `pick_no`, `quit_esc`, `quit_ctrl_c`, `not_a_tty`), `test_notes_pty` (`utf8_note`, `edit_keys`, `scroll_notes`, `quit_ctrl_c`, `not_a_tty`) and `test_settings_all_pty` (`apply_yes`, `progress_advances`, `spinner_animates`, `apply_no`, `cancel_esc`, `edit_name`, `edit_cancel`, `read_notes`, `quit_esc`, `quit_q`, `quit_ctrl_c`, `quit_ctrl_c_while_applying`, `quit_q_while_applying`, `not_a_tty`) create through the shared `tests/pty_harness.h` (24 cases). They wait for ticks (about 1.5 s for a full apply) and do not measure intervals | Linux, real Chakai and Kuchi (fetched), `openpty` from glibc (`-lutil` when needed) |

Fakes (under `tests/fakes/`):

| Fake | Replaces upstream behavior | What it provides | Path |
|------|----------------------------|------------------|------|
| `chakai_fake` | Chakai's runtime loop behavior (poll an event, call update, redraw) | A tiny scripted driver: `cf_script(&driver, "down down enter resize:80x24 ctrl+c")` feeds key / resize / tick messages to a widget's `update` through an adapter and records the events it returned; the test then calls the widget's `view` and compares the string with a golden. `cf_visible` prints ESC readably in failures. Tokens added for M1: `del`, `f5`, `U+<hex>` (a character by Unicode scalar value, for multibyte typing) and `tick:<id>` (a `CHAKAI_MSG_TICK`, Chakai >= v0.2.0; every widget except the spinner must ignore it, and the spinner reacts only to its own id). Message types come from the real Chakai headers | `tests/fakes/chakai_fake.h`, `tests/fakes/chakai_fake.c` |

Irodori has no fake: it is pure (no I/O), so unit tests use the real one. The unit tests
link the real `ishidatami` library (and, transitively, Chakai and Kuchi libraries that
they never call).

The `integration` tier needs a pty (it runs fine in the Podman image, no `-it` needed), but
it does not exercise a real terminal emulator, and Windows-specific console behavior is
exercised only by native Windows runs, not in the Linux image (there is no automated
Windows console test).

---

## Podman

Run from the root of this repo in PowerShell. Mount the parent folder only if you want
the local-override flags above; otherwise mounting just this repo is enough.

```powershell
# one-time: build the image
podman build -t ishidatami-dev -f Containerfile .

# start a shell in the container (repo + siblings mounted)
podman run --rm -it -v "$((Resolve-Path ..).Path):/work" -w /work/Ishidatami ishidatami-dev bash

# inside the container (add the -DFETCHCONTENT_SOURCE_DIR_* flags for local checkouts)
cmake -S . -B build-linux -G Ninja -DFETCHCONTENT_SOURCE_DIR_CHAKAI=/work/Chakai -DFETCHCONTENT_SOURCE_DIR_IRODORI=/work/Irodori
cmake --build build-linux
ctest --test-dir build-linux -L unit --output-on-failure
```

Without local checkouts, drop the two `-DFETCHCONTENT_SOURCE_DIR_*` flags; the
dependencies are then fetched by tag (the container needs network access for that).

If the mount is empty, run `podman machine start` first and make sure the repo
is under a folder shared with the Podman machine (`C:\Users\...` by default).

The image has gcc, cmake, ninja and gdb. `-it` is needed for an interactive shell. The
`integration` tests create their own pseudo-terminal, so
`ctest --test-dir build-linux -L integration` also works without `-it` (see Standalone mode).

---

## Native Windows (gcc / MSVC)

Install a gcc toolchain (WinLibs build of MinGW-w64):

- Download: <https://winlibs.com/> (pick a UCRT, POSIX threads build)
- Or with winget: `winget install BrechtSanders.WinLibs.POSIX.UCRT`
- Alternative: MSYS2, <https://www.msys2.org/>

Open a new terminal so `gcc` is on `PATH`, then:

```powershell
gcc --version
cmake -S . -B build-win -G "MinGW Makefiles"
cmake --build build-win
ctest --test-dir build-win -L unit --output-on-failure
```

MSVC is also supported (see [tech-stack.md](tech-stack.md)); use the
"Developer PowerShell for VS" and `cmake -S . -B build-msvc`.
