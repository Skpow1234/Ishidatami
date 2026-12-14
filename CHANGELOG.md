# Changelog

All notable changes to this project are documented here, in the style of
[Keep a Changelog](https://keepachangelog.com/). Versions follow the policy in
[docs/contract.md](docs/contract.md#versioning).

## [Unreleased]

## [0.2.1] - 2026-12-14

Adopts Irodori v0.2.0. Version decision: a patch tag, not v0.3.0 (the contract ties minors to
milestones and nothing here breaks existing output; see
[docs/contract.md](docs/contract.md#decisions-made-in-v021)). `project(VERSION)` and
`ISHIDATAMI_VERSION_*` are 0.2.1.

- Dependencies: `IRODORI_TAG` is now `v0.2.0` (still declared first, so it wins over Chakai's own
  declaration); the Requires tables in the README and `docs/` say Irodori >= v0.2.0. Chakai stays at
  `v0.2.0`.
- Clipping: the right-edge cut of every row (list items, confirm prompt, input, viewport) is now
  `irodori_truncate` / `irodori_fit` / `irodori_pad` instead of the per-character clip in
  `src/internal.h`, so a skin-tone emoji, a ZWJ sequence or a flag pair is cut whole or not at all.
  Kept local, because Irodori does not do them: sanitizing (control characters dropped, invalid
  bytes shown as U+FFFD) and skipping leading columns for the viewport's horizontal scroll (this
  left edge stays per character, a wide character cut by it becomes blanks). Every existing golden
  is byte-identical except the one below.
- New: optional ellipsis. `IshidatamiList.ellipsis` and `IshidatamiConfirm.ellipsis` (`NULL` by
  default = the hard cut of 0.2.0): an item / prompt that does not fit ends in it, counted against the
  width (at most 16 columns of it are used, sanitized like text; one wider than the room shows only the
  part that fits). The viewport and input have none.
- Colours: styled output at 16 / 256 colours no longer omits RGB styles; `irodori_render` degrades the
  style to the level (the widgets do not degrade by hand). The `test_list_view` golden "no degrade in
  Irodori v0.1.0: rgb omitted" now expects `ESC[1;30m` at 16 colours (was `ESC[1m`) and `ESC[1;38;5;16m` at
  256, and is renamed `custom_styles_are_used_and_degraded_to_the_level`.
- Fix: the zero-width marks of a character cut by the viewport's left edge no longer stay behind on the
  blank that replaces it (regression test in `test_clip`).
- Tests: 31 new unit cases (216 in total): `test_fit` (20: ellipsis, wide characters / combining marks /
  ZWJ / skin tone / flags at the boundary, exact-width rows, rows compared with `irodori_fit` called
  directly for 4 texts x 4 ellipses x 24 widths, confirm one- and two-row layouts), `test_degrade` (9:
  RGB and indexed colours at 16 / 256 / none through list, confirm, input and viewport) and 2 in
  `test_clip`; `test_version` now requires Irodori >= 0.2. The 10 pty integration cases are unchanged.
- Verified on Linux (gcc 15, Podman): Debug with `-Werror`, Release and ASan + UBSan, the integration
  cases repeated 15 times per build; plus a one-off differential run against the 0.2.0 clip (20,000
  random strings, four widgets, random widths and levels: identical output except the 63 viewport rows
  fixed above). NOT verified: native Windows / MSVC (CI only), real terminal emulators.
- Docs: contract (new "Decisions (made in v0.2.1)", Compatibility, Open item 4), milestones (the M1 item
  "Clip + Irodori truncate verified" is ticked), relations, development, architecture, README.

## [0.2.0] - 2026-12-14

Work towards 0.2.0 (M1, input + viewport). `project(VERSION)` and `ISHIDATAMI_VERSION_*` are still
0.1.0; they are bumped, together with this section becoming `[0.2.0]`, in the release change.

- Input widget (`ishidatami/input.h`, `src/input.c`): single-line UTF-8 text in a caller-lent
  buffer. `ishidatami_input_init` / `_set_width` / `_set_text` / `_update` / `_view`; events
  `NONE` / `MOVED` / `CHANGED` / `SUBMITTED` / `CANCELLED`. The caret moves and deletes by
  cluster (a character plus its combining marks); Left / Right / Home / End / Backspace / Delete,
  Ctrl+A / E / U / K / W, Enter, Esc; `cap` and `max_chars` limits; placeholder; retained
  horizontal scroll; the focused view draws the caret cell and parks the terminal cursor on it
  (append the focused input last in a frame).
- Viewport widget (`ishidatami/viewport.h`, `src/viewport.c`): scrollable multi-line text
  borrowed from the caller. `ishidatami_viewport_init` / `_set_text` / `_set_size` / `_scroll_to` /
  `_update` / `_view`; vertical and horizontal scrolling (arrows, PageUp / PageDown, Home / End,
  `hjkl` / `gG`), no wrapping, `scroll_to(INT_MAX, ...)` follows the tail.
- Clipping (`src/internal.h`): the shared clip can now skip leading columns (a wide character cut
  by the left edge becomes blanks, accents leave with their base); list and confirm are unchanged.
  `test_clip` checks exact column counts, split characters and sanitizing across list, input and
  viewport. Irodori truncate / pad is still not used (Irodori v0.2.0 is not tagged): the M1
  "Clip + Irodori truncate verified" item is only half done.
- Example `examples/notes_screen.c` (input + viewport in a real Chakai program); `settings_screen`
  and `notes_screen` take the colour level from `chakai_view_color_level` instead of reading
  `NO_COLOR` themselves.
- Dependencies: `CHAKAI_TAG` is now `v0.2.0` (Irodori stays declared first at `v0.1.0`); the
  Requires tables in `docs/relations.md`, `docs/contract.md`, `docs/milestones.md` and the README
  say Chakai >= v0.2.0.
- Tests: 95 new unit cases (185 in total: `test_input_update`, `test_input_view`,
  `test_viewport_update`, `test_viewport_view`, `test_clip`, four new goldens in `test_golden`)
  and 5 new pty integration cases (10 in total, `test_notes_pty`; the pty mechanics moved to
  `tests/pty_harness.h`). `chakai_fake` learned `del`, `f5`, `U+<hex>` and `tick:<id>` tokens.
- Docs: contract decisions for M1, milestones (M1 checklist and honest verification note),
  architecture layout, development notes.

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
