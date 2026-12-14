# Changelog

All notable changes to this project are documented here, in the style of
[Keep a Changelog](https://keepachangelog.com/). Versions follow the policy in
[docs/contract.md](docs/contract.md#versioning).

## [Unreleased]

## [0.1.0] - 2026-12-12

- Initial documentation baseline.
- M0 (List + Confirm): static library `ishidatami` / `Ishidatami::ishidatami` (C17) with the
  `list` and `confirm` widgets (`ishidatami/list.h`, `ishidatami/confirm.h`) and the core
  header `ishidatami/ishidatami.h` (`ISHIDATAMI_VERSION_*`, limits, `IshidatamiError`).
  Widgets are retained structs with a pure `update(state, ChakaiMsg)` that returns an event
  and a `view(state, x, y, w, h, level, dst, dst_sz)` that renders an ANSI string into a
  caller buffer (size query, all-or-nothing). Clipping is width-correct (CJK, combining
  marks) over `irodori_width`, text is sanitized; no Irodori truncate needed.
- Build: `cmake/Dependencies.cmake` pins Irodori v0.1.0 and Chakai v0.1.0 by tag (Irodori
  is made available first so Ishidatami's pin wins); `ISHIDATAMI_WARNINGS_AS_ERRORS`,
  `ISHIDATAMI_BUILD_TESTS`, `ISHIDATAMI_BUILD_EXAMPLES` (tests/examples only when
  top-level); version macros are checked against `project(VERSION)` at configure time;
  install rules.
- Tests: 90 unit cases (`chakai_fake` scripted driver, goldens at `IRODORI_COLOR_NONE` and
  styled levels, version test) and 5 pty integration cases for `examples/settings_screen.c`.
- CI: `.github/workflows/ci.yml` (Ubuntu gcc with warnings as errors, unit + integration;
  Windows MSVC, unit).
- Docs: contract decisions for M0 recorded, milestones, architecture layout and
  development docs updated (Chakai pin is now `v0.1.0`).
- Fix: row padding no longer relies on a 32-byte array initialized from a 33-byte literal, which
  GCC 15 rejects under `-Werror` (`-Wunterminated-string-initialization`); regression test covers
  rows around the 32-column padding chunk. The Containerfile now uses `gcc:15` to match CI.
