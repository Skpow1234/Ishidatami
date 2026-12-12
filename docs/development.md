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
```

Use a separate build folder per environment (`build-win`, `build-linux`,
`build-msvc`) so CMake caches do not clash.

---

## Dependencies

The authoritative list (kind, minimum version, what it is used for) is in
[relations.md](relations.md#requires). Ishidatami requires Chakai and Irodori, both
`hard` and linked in `core`.

They are resolved with CMake `FetchContent` by git **tag**, declared in the planned
file `cmake/Dependencies.cmake`, one CACHE variable per dependency (`CHAKAI_TAG`,
`IRODORI_TAG`):

```cmake
# cmake/Dependencies.cmake
include(FetchContent)
set(CHAKAI_TAG "main" CACHE STRING "Chakai git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(chakai
  GIT_REPOSITORY https://github.com/Skpow1234/Chakai.git
  GIT_TAG        ${CHAKAI_TAG})
FetchContent_MakeAvailable(chakai)   # provides Chakai::chakai

set(IRODORI_TAG "v0.1.0" CACHE STRING "Irodori git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(irodori
  GIT_REPOSITORY https://github.com/Skpow1234/Irodori.git
  GIT_TAG        ${IRODORI_TAG})
FetchContent_MakeAvailable(irodori)  # provides Irodori::irodori
```

- **Bootstrap rule:** until the first tag of a dependency exists, the default pin is
  `main`. This is temporary; switch the default to the tag (e.g. `v0.1.0`) as soon as it
  exists. Progress/spinner (M2) needs Chakai >= v0.2.0.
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
run the integration tests (`ctest -L integration`) -> tag Ishidatami.

The `Foundation/` folder is only a local convenience for working on several repos at
once. Nothing in this repo requires it.

---

## Standalone mode

After cloning only this repo and running cmake, `ctest -L unit` passes. Upstream
**headers** (Chakai message types, Irodori) come from the pinned tags; fakes replace
only upstream **behavior**, never upstream headers.

| CTest label | What it covers | Needs |
|-------------|----------------|-------|
| `unit` | Every widget (list, confirm, input, viewport, progress/spinner) as a pure `update` / `view` function: scripted messages in, golden rendered output compared | No terminal, no network; `chakai_fake`; real Irodori (it is pure) |
| `integration` | The `settings_screen` example (all five widgets) running in a real Chakai program | Real Chakai (and its own upstream), real tty |

Fakes (under `tests/fakes/`):

| Fake | Replaces upstream behavior | Minimal subset it must provide | Planned path |
|------|----------------------------|--------------------------------|--------------|
| `chakai_fake` | Chakai's runtime loop behavior (program run loop, tick delivery, terminal I/O) | A tiny scripted driver: feed a scripted sequence of key / tick / resize messages to a widget's `update`, then call `view` and capture the rendered string for golden comparison. Message type definitions come from the real Chakai headers at the pinned tag | `tests/fakes/chakai_fake.h`, `tests/fakes/chakai_fake.c` |

Irodori has no fake: it is pure (no I/O), so unit tests use the real one.

What can **not** run in a container / plain CI: the `integration` tier needs a real tty
(the `settings_screen` example is interactive), so run it natively in a terminal.
Windows-specific console behavior is exercised only by native Windows runs, not in the
Linux image.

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

The image has gcc, cmake, ninja and gdb. `-it` is needed for an interactive shell; the
`integration` tier still needs a real tty (see Standalone mode).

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
