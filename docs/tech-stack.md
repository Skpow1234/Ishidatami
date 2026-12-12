# Ishidatami - Tech stack

## Tech stack

| Choice | Recommendation |
|--------|----------------|
| Language | **C17** |
| Build | CMake target `ishidatami` (static); optional per-widget object libs |
| Test | Widget update unit tests; golden render snapshots |
| Deps | Chakai + Irodori |
| Headers | One header per widget **or** `ishidatami.h` umbrella — prefer per-widget for clarity |
