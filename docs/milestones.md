# Ishidatami - Milestones

## Milestones

| Milestone | Release tag | Requires (upstream) |
|-----------|-------------|---------------------|
| M0 — List + Confirm | v0.1.0 | Chakai >= v0.1.0, Irodori >= v0.1.0 |
| M1 — Input + Viewport | v0.2.0 | Chakai >= v0.2.0, Irodori >= v0.1.0 (v0.2.0); Irodori >= v0.2.0 since the v0.2.1 follow-up (truncate / pad / fit swap) |
| M2 — Progress / spinner | v0.3.0 | Chakai >= v0.2.0 (tick commands), Irodori >= v0.2.0 |
| M3 — Polish | v0.4.0 | Chakai >= v0.2.0, Irodori >= v0.2.0 |

See [relations.md](relations.md#requires) for the authoritative dependency table and
[contract.md](contract.md#versioning) for the tag scheme.

### M0 — List + Confirm (release: v0.1.0)
**Goal:** the two simplest widgets work as pure update/view functions with a first demo.

**Deliverables:**
- [x] List selection (up/down/enter) - plus Home/End/PageUp/PageDown, j/k, optional wrap, scrolling; 21 + 23 unit cases (update, view)
- [x] Confirm modal - yes/no highlight, y/n/Esc/Enter, answered-once; 15 + 18 unit cases (update, view)
- [x] Example: pick item → confirm (`examples/settings_screen.c`, a real Chakai program; 4 pty scenarios in `ctest -L integration`)

**Verify:** `ctest -L unit` passes the list and confirm golden tests; the example picks an item and shows the confirm modal.

**Scope notes (honest status):**
- Verified on Linux (gcc 14, Podman: Debug, Release, ASan + UBSan, repeated pty runs). Not run on native Windows / MSVC, and the demo has only been driven through a pseudo-terminal, not a real terminal emulator.
- Clipping uses the widgets' own width-correct clip over `irodori_width` (Irodori v0.1.0 has no truncate); see [contract.md](contract.md#decisions-made-in-m0). The "Clip + Irodori truncate verified" item moved to M1.
- No region-reporting hook and no focus-handoff helpers yet (M3); `focused` is a plain field.
**Requires:** Chakai >= v0.1.0, Irodori >= v0.1.0.

### M1 — Input + Viewport (release: v0.2.0)
**Goal:** text entry and scrolling work and are clipped correctly.

**Deliverables:**
- [x] Single-line input (UTF-8 basic) - caret by character cluster (combining marks stay with their base), Left/Right/Home/End/Backspace/Delete, Ctrl+A/E/U/K/W, Enter / Esc events, bounded caller buffer, `max_chars`, placeholder, horizontal scroll; 23 + 19 unit cases (update, view)
- [x] Viewport scroll - vertical and horizontal scrolling of borrowed multi-line text (Up/Down/PageUp/PageDown/Home/End, vim keys, Left/Right), `set_text` / `set_size` / `scroll_to`; 20 + 20 unit cases (update, view)
- [x] Clip + Irodori truncate verified (done in the v0.2.1 follow-up, not in v0.2.0) - the **clip** is verified (9 `test_clip` cases plus the multibyte goldens in every view suite: exact column counts at every width and scroll offset, no split characters, accents stay with their base, identical sanitizing in list / input / viewport). The **Irodori truncate** half: `IRODORI_TAG` is v0.2.0 and the right-edge cut of every row is now `irodori_truncate` / `irodori_fit` / `irodori_pad`; the sanitizer and the viewport's left-edge skip stay local (Irodori has neither). Checked by `test_fit` (20 cases, including rows compared with `irodori_fit` called directly for 4 texts x 4 ellipses x 24 widths), `test_clip` (now 11 cases) and a one-off differential run against the old clip (20,000 random strings, identical except the documented left-edge mark fix); see [contract.md](contract.md#decisions-made-in-v021)
- [x] Example: type notes into an input, read them in a viewport (`examples/notes_screen.c`, a real Chakai program; 5 pty scenarios in `ctest -L integration`) - added beyond the original deliverables; M1 has no Exit criterion

**Verify:** `ctest -L unit` passes input, viewport and clip golden tests (including multibyte cases).

**Scope notes (honest status):**
- Verified on Linux (gcc 15, Podman: Debug with `-Werror`, Release, ASan + UBSan, `ctest -L integration` repeated 15 times per build, Chakai v0.2.0 fetched by tag from a clean build directory). Not run on native Windows / MSVC (the code is written for C17 and MSVC `/W4`, but it has not been compiled there), and the demos have only been driven through a pseudo-terminal, not a real terminal emulator (so the caret / terminal-cursor behaviour is untested on real terminals).
- v0.2.0 was built and tested against Chakai v0.2.0 and Irodori v0.1.0; the v0.2.1 follow-up against Chakai v0.2.0 and Irodori v0.2.0 (216 unit + 10 integration cases; Debug with `-Werror`, Release and ASan + UBSan on Linux gcc 15 in Podman, the integration cases repeated 15 times per build; still not run on native Windows / MSVC or in a real terminal emulator, and the pty scenarios do not exercise the ellipsis or degraded colours). M1 uses from Chakai v0.2.0 only `ChakaiMsg` (with the new `id` / tick type, which the widgets ignore) and `chakai_view_color_level` (the demos); no tick command is used before M2.
- The "Irodori truncate" decision was deferred in v0.2.0 and made in v0.2.1: see [contract.md](contract.md#decisions-made-in-v021). Open: a cluster-aware left edge and a default ellipsis (contract Open items).
- Still not in M1 (later milestones): password masking, selection / clipboard, word-wise Ctrl+Left/Right, text wrapping and a scrollbar in the viewport, tab expansion, region reporting and focus handoff helpers (M3).
**Requires:** Chakai >= v0.2.0, Irodori >= v0.1.0 for the v0.2.0 tag; Irodori >= v0.2.0 from v0.2.1 on.

### M2 — Progress / spinner (release: v0.3.0)
**Goal:** progress and spinner animate on ticks and all five widgets compose in one screen.

**Deliverables:**
- [x] Determinate bar - integer `value` / `total`, rounding down (100% only when complete), ASCII and BLOCKS (1/8-cell) glyph sets, label, percent text, styles, narrow-region layout priority; 9 + 18 unit cases (state, view)
- [x] Spinner frames on Chakai tick - one tick id, `start` / `update` / `tick_cmd` / `stop` protocol over Chakai's one-shot ticks, ASCII / Braille / custom frames, idle text, no tick leak; 14 + 11 unit cases (update, view) with scripted `tick:<id>` messages
- [x] Settings screen using all five - `examples/settings_all.c`: list + input + viewport + progress + spinner + confirm (the spinner is the indeterminate half of the fifth widget, see [contract.md](contract.md#decisions-made-in-m2)); 10 unit cases composing the widgets (`test_compose`) and 14 pty scenarios in `ctest -L integration`

**Exit:** settings-style UI with **zero** raw VT in app code. Met: `examples/settings_all.c` contains no escape spelling (`\x1b`, `\033`, `\e`, `\u001b`, `\x9b`, a literal ESC byte), checked by `tests/check_no_raw_vt.cmake` (CTest `example_settings_all.no_raw_vt`; the check itself is tested with 8 sample spellings). It is a source check: it does not look at what the program prints.

**Verify:** `ctest -L unit` passes progress/spinner tests with scripted tick messages; `ctest -L integration` runs the `settings_all` example in a real Chakai program on a pseudo-terminal (spinner animates, progress advances, quit paths, terminal restored, nothing printed after quitting).

**Scope notes (honest status):**
- Verified on Linux (gcc 15, Podman: Debug with `-Werror`, Release with `-Werror`, ASan + UBSan; 287 unit + 24 integration = 311 cases each, `ctest -L integration` repeated 15 times per build; Chakai v0.2.0 and Irodori v0.2.0 fetched by tag). Hand-made mutations of the spinner (ignore the id, ignore `running`, tick while stopped) fail the unit tests. Not run on native Windows / MSVC, and the demo has only been driven through a pseudo-terminal, not a real terminal emulator; the look of the Braille / block glyphs in real fonts and the timing precision of ticks were not checked.
- Not built: an indeterminate progress bar (the spinner covers it), repeating / drift-free ticks (Chakai has one-shot ticks only), see contract Open items 13-15. Region reporting and focus handoff helpers stay in M3.
**Requires:** Chakai >= v0.2.0 (tick commands), Irodori >= v0.2.0.

### M3 — Polish (release: v0.4.0)
**Goal:** widgets hand off focus cleanly and are covered by goldens and documentation.

**Deliverables:**
- [ ] Focus handoff helpers (or region reporting for apps/Toi to register in Ryouiki)
- [ ] Golden snapshots per widget
- [ ] Document keyboard map per widget

**Verify:** `ctest -L unit` runs a golden snapshot for every widget; each widget's keyboard map is documented.
**Requires:** Chakai >= v0.2.0, Irodori >= v0.2.0.

---

## Suggested start

Guidance, not a requirement: build M0 (list + confirm) first; it is the smallest slice
that exercises the whole update/view/golden pipeline. Do not add new widgets until the
M2 exit is green.

---

## Success metrics

1. Settings example imports only Ishidatami + Chakai + Irodori (no direct Kuchi, Todomari or Ryouiki use).
2. All five widgets keyboard-usable without mouse.
3. Render goldens pass on CI.
4. New widget proposals rejected until M2 exit is green.

Features beyond M3: see [roadmap.md](roadmap.md).
