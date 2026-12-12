# Ishidatami - Tech stack

## Tech stack

| Choice | Recommendation |
|--------|----------------|
| Language | **C17** |
| Build | CMake target `ishidatami` (static, exported as `Ishidatami::ishidatami`); optional per-widget object libs |
| Containers | Podman (Linux gcc image via `Containerfile`); see [development.md](development.md) |
| Test | Widget update unit tests (label `unit`, `chakai_fake`); golden render snapshots; `settings_screen` integration (label `integration`) |
| Deps | See [relations.md#requires](relations.md#requires); fetched by git tag via CMake FetchContent (see [development.md](development.md#dependencies)) |
| Headers | One header per widget **or** `ishidatami.h` umbrella — prefer per-widget for clarity |
