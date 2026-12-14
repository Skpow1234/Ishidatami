# Ishidatami - Contract

What Ishidatami promises to code that includes it. Derived from the layout and API
sketch in [architecture.md](architecture.md); the additions and deviations made for
v0.1.0 are listed under [Decisions (made in M0)](#decisions-made-in-m0).

## Public headers

| Header | Purpose | Stability | Status |
|--------|---------|-----------|--------|
| `ishidatami/ishidatami.h` | Core header: `ISHIDATAMI_VERSION_*`, view limits (`ISHIDATAMI_MAX_VIEW_WIDTH` / `_HEIGHT` / `_COORD`), `IshidatamiError`. Does **not** include the widgets | experimental | v0.1.0 |
| `ishidatami/list.h` | List widget: vertical selection (`IshidatamiList`, `ishidatami_list_init` / `_set_height` / `_update` / `_view`) | experimental | v0.1.0 |
| `ishidatami/confirm.h` | Confirm widget: modal yes/no (`IshidatamiConfirm`, `ishidatami_confirm_init` / `_reset` / `_update` / `_view`) | experimental | v0.1.0 |
| `ishidatami/input.h` | Input widget: single-line text (UTF-8 basic) | experimental | planned (M1) |
| `ishidatami/viewport.h` | Viewport widget: scrollable text/region | experimental | planned (M1) |
| `ishidatami/progress.h` | Progress widget: determinate bar + indeterminate spinner (tick-driven) | experimental | planned (M2) |

Each widget follows the same `update` / `view` pattern as the list. Include the
per-widget headers you use (plus `ishidatami.h` for the shared codes, which they include
for you). Everything under `src/` (including `src/internal.h`) is internal and not
installed.

---

## Versioning

- Tag scheme (same in every Foundation repo): M0 -> `v0.1.0`, M1 -> `v0.2.0`,
  M2 -> `v0.3.0`, M3 -> `v0.4.0`.
- **0.x policy:** all releases before 1.0.0 are 0.x; a minor bump MAY break the API.
- **v1.0.0** = the success metrics in [milestones.md](milestones.md) are met and this
  contract is declared stable.
- **Version macros:** `ISHIDATAMI_VERSION_MAJOR`, `ISHIDATAMI_VERSION_MINOR`,
  `ISHIDATAMI_VERSION_PATCH` in `ishidatami/ishidatami.h`. CMake fails at configure
  time if they disagree with `project(Ishidatami VERSION ...)`, and a unit test
  (`test_version`) checks them again against the project version.
- **CMake targets:** `Ishidatami::ishidatami` (exported); the plain target `ishidatami`
  is also created.
- **Pinning:** consumers pin an exact tag (e.g. `ISHIDATAMI_TAG` in their own
  `cmake/Dependencies.cmake`). Until the first tag exists the temporary pin is `main`.
- **Upgrade flow:** tag the upstream first, then bump the consumer's `<DEP>_TAG`
  (for Ishidatami's own upstreams: `CHAKAI_TAG`, `IRODORI_TAG`).

---

## API stability

| API group | Status | Notes |
|-----------|--------|-------|
| List (`ishidatami_list_*`, `IshidatamiList`) | experimental | Shape taken from the API sketch plus the decisions below; not stable before v1.0.0 |
| Confirm (`ishidatami_confirm_*`, `IshidatamiConfirm`) | experimental | Same `update` / `view` pattern |
| Input | experimental | Planned (M1); UTF-8 handling and buffer bounds may change |
| Viewport | experimental | Planned (M1) |
| Progress / spinner | experimental | Planned (M2); needs Chakai tick (Chakai >= v0.2.0) |
| Focus / blur helpers | experimental | M0 only has the `focused` field; handoff helpers are planned for M3 |
| Region reporting | experimental | No hook in v0.1.0, see Open items |
| Keyboard maps per widget | experimental | Listed under Decisions for M0; the full documentation is an M3 item |
| Anything under `src/`, per-widget object libs | internal | No compatibility promise |

---

## Conventions

- **Prefix:** public symbols use `ishidatami_` (functions) and `Ishidatami` (types);
  macros use `ISHIDATAMI_`.
- **Ownership / lifetime:** each widget owns or clearly borrows its state. `items`
  (list) and `prompt` / labels (confirm) are borrowed (`const char *`): the caller keeps
  them alive for as long as the widget uses them. Widgets do not free caller memory and
  never allocate.
- **Update / view split:** `update` is the only function that mutates widget state;
  `view` takes `const` state and renders into a clipped region `(x, y, w, h)`.
- **Painting:** all styling goes through Irodori (`irodori_render`, `irodori_width`);
  widgets respect `w,h`.
- **Error handling:** widgets are total over their inputs: malformed or unexpected
  messages are ignored, never fatal. Fallible calls return `int` (see Decisions).
- **Thread safety:** none. A widget must be used from the single thread that runs the
  Chakai update/view loop.
- **No hidden global state, no console I/O:** no `printf`, Win32 console or POSIX tty
  calls; no static mutable state.
- **Static library only:** source compatibility between tags per the 0.x policy; no ABI
  promise.

---

## Decisions (made in M0)

Made while implementing M0 (v0.1.0); all of them stay `experimental` and may change in a
0.x minor. They resolve the matching items that used to be open.

- **Output type (was Open item 5).** `view` renders into a **caller buffer**
  (`char *dst, size_t dst_sz`), not into a Chakai view directly. Reason: `ChakaiView` is
  opaque and only exists inside a running Chakai program, so a pure unit test could not
  create one; a string result is also what Chakai (`chakai_view_append`) and Kuchi (ANSI
  string present) consume. The app appends the returned string to its frame:
  `n = ishidatami_list_view(...); if (n > 0) chakai_view_append(out, buf, (size_t)n);`.
  The string is UTF-8 with ANSI/VT sequences, NUL-terminated.
- **Signatures (the sketch's `void *out_buf` is replaced).**

  ```c
  int  ishidatami_list_init(IshidatamiList *l, const char *const *items, int count);
  int  ishidatami_list_set_height(IshidatamiList *l, int height);
  IshidatamiListEvent ishidatami_list_update(IshidatamiList *l, const ChakaiMsg *msg);
  int  ishidatami_list_view(const IshidatamiList *l, int x, int y, int w, int h,
                            irodori_color_level level, char *dst, size_t dst_sz);

  int  ishidatami_confirm_init(IshidatamiConfirm *c, const char *prompt, bool default_yes);
  void ishidatami_confirm_reset(IshidatamiConfirm *c);
  IshidatamiConfirmEvent ishidatami_confirm_update(IshidatamiConfirm *c, const ChakaiMsg *msg);
  int  ishidatami_confirm_view(const IshidatamiConfirm *c, int x, int y, int w, int h,
                               irodori_color_level level, char *dst, size_t dst_sz);
  ```

  Differences from the sketch: `items` is `const char *const *` (accepts both
  `const char **` and `const char *const []`); `update` **returns an event**
  (`NONE` / `MOVED` / `SELECTED` for the list; `NONE` / `CHANGED` / `YES` / `NO` for the
  confirm) so an app does not have to diff the state; `view` takes the Irodori colour
  level because Chakai v0.1.0 does not hand it to `view` (see Open items); the list has
  extra state `selected`, `height`, `wrap` and three `IrodoriStyle` fields.
- **Error return style (was Open item 7).** Fallible functions return `int`: `>= 0` on
  success (`ISHIDATAMI_OK` = 0 for `init` / `set_height`, bytes written excluding the NUL
  for `view`), a negative `IshidatamiError` on failure, the same convention as Irodori
  and Chakai: `ISHIDATAMI_ERR_ARG` (NULL / out-of-range argument), `ISHIDATAMI_ERR_BUFFER`
  (output does not fit), `ISHIDATAMI_ERR_STATE` (hand-edited, inconsistent struct). A
  failed `init` leaves the struct untouched. `update` cannot fail: it returns `NONE` for
  anything it does not understand (NULL arguments, non-key messages, an unfocused,
  inconsistent or (confirm) already answered widget). No `ishidatami_strerror` yet.
- **`view` output rules.** Every row of the region is addressed with an absolute cursor
  move `ESC[<y+1>;<x+1>H` and padded with spaces to `w` columns, so stale cells inside the
  region are overwritten and nothing outside it is touched (no `ESC[K` / `ESC[J`, no
  newlines). `x`, `y`, `w`, `h` are 0-based cells; `w == 0` or `h == 0` writes nothing and
  returns 0; negative values, `x` / `y` above `ISHIDATAMI_MAX_COORD` or `w` / `h` above
  `ISHIDATAMI_MAX_VIEW_WIDTH` / `_HEIGHT` (1024) are `ISHIDATAMI_ERR_ARG`. Size query:
  `dst == NULL` with `dst_sz == 0` returns the bytes needed. All-or-nothing: on any
  failure `dst[0] == '\0'`. The app still owns clearing the rest of the screen (the demo
  sends `ESC[2J` first).
- **Clipping approach (was Open item 3).** M0 does **not** need Irodori v0.2.0: Irodori
  v0.1.0 has no truncate / pad, so `src/internal.h` clips with `irodori_width()` applied to
  each UTF-8 character (a wide character that does not fit is not drawn and the cell is
  padded with a space, a zero-width combining mark stays with its base) and styles each
  segment with `irodori_render()`. Item and prompt text is also sanitized: control
  characters (C0, DEL, C1) are dropped so embedded escape sequences stay inert, and each
  invalid UTF-8 byte is shown as U+FFFD (1 column, as Irodori counts it). In M1 the
  hand-written clip can be replaced by `irodori_truncate` (tracked in Open items); the
  Requires table stays at Irodori >= v0.1.0 for M0.
- **Region reporting (Open item 1, partly decided).** The caller passes `(x, y, w, h)` to
  `view`, so it already knows the rectangle a widget occupies; v0.1.0 adds **no**
  reporting hook. Whether one is needed stays open (see Open items).
- **Umbrella header and version macros (was Open item 4).** Per-widget headers are kept
  (as tech-stack.md prefers). `ishidatami/ishidatami.h` is a small **core** header (version
  macros, limits, `IshidatamiError`) that the widget headers include; it deliberately does
  not include the widgets, so there is no include cycle and an app only pulls what it uses.
  The `ISHIDATAMI_VERSION_*` macros live there.
- **Focus.** `focused` is a public field, set to `true` by `init`; an unfocused widget
  ignores every key (it still renders, with a dim "blur" style). The app moves the focus by
  assigning the field. Handoff helpers are an M3 item.
- **Key bindings (when focused; messages with Ctrl or Alt are ignored, Shift is allowed).**

  | Widget | Keys |
  |--------|------|
  | List | Up / `k`, Down / `j` move (clamped; wrapped when `wrap` is set); Home / `g`, End / `G` first / last; PageUp / PageDown move by `height` rows (1 while `height` is 0); Enter selects the item under the cursor (`selected`, event `SELECTED`, repeatable) |
  | Confirm | Left chooses Yes, Right chooses No, Tab toggles; Enter answers with the highlighted choice; `y` / `Y` answers Yes, `n` / `N` answers No; Esc answers No. The answer is reported once; an answered confirm ignores all keys until `ishidatami_confirm_reset()` |

- **Scrolling.** The list keeps a retained `offset`. `view` is `const` and does not know
  the height `update` will be drawn with, so the app tells the list its row count with
  `ishidatami_list_set_height()` (also on resize); `update` then keeps the cursor inside
  the window. `view` additionally clamps the offset it draws so the cursor is always
  visible even if the app never called `set_height` (scrolling is then not retained).
- **Limits.** `ISHIDATAMI_LIST_MAX_ITEMS` = 65535 items; a larger count is rejected by
  `init` and treated as a bad state by the other functions.
- **Styles.** Defaults: list cursor row = reverse + ANSI cyan (blur: dim), confirm prompt =
  bold, highlighted button = `[Label]` in reverse + cyan (blur: dim). At
  `IRODORI_COLOR_NONE` Irodori emits no escapes, so the markers (`> ` and `[ ]`) carry the
  information. Irodori v0.1.0 does not degrade colours: a style colour the level cannot
  express is omitted.
- **Dependencies in CMake.** `cmake/Dependencies.cmake` declares and makes available
  **Irodori first, then Chakai**. FetchContent keeps the first declaration of a name, so
  Ishidatami's `IRODORI_TAG` wins and Chakai's own (also `v0.1.0`) declaration is ignored;
  both libraries then link the single `Irodori::irodori`. Kuchi is only declared by Chakai
  (`KUCHI_TAG` of the Chakai tag), Ishidatami never calls it. If `IRODORI_TAG` and the
  Irodori tag Chakai expects ever differ, Ishidatami's pin is used for both.

---

## Compatibility

Mirrors the Requires table in [relations.md](relations.md#requires).

| Ishidatami | Chakai | Irodori |
|------------|--------|---------|
| v0.1.0 (M0) | >= v0.1.0 | >= v0.1.0 |
| v0.2.0 (M1) | >= v0.1.0 | >= v0.2.0 (truncate verification, see Open items) |
| v0.3.0 (M2) | >= v0.2.0 (tick commands) | >= v0.2.0 |
| v0.4.0 (M3) | >= v0.2.0 | >= v0.2.0 |

M0 is built and tested against Chakai v0.1.0 and Irodori v0.1.0 exactly.

Release notes: see [CHANGELOG.md](../CHANGELOG.md).

---

## Open items

Not decided yet; flagged here, not resolved:

1. **Region-reporting hook.** `view` receives `x, y, w, h` from the caller, so the caller
   knows the rectangle it passed, and M0 has no hook. Whether widgets must also *report*
   a region (for example a content size such as "rows I would like", so apps/Toi can
   register it in Ryouiki as a hit target), and its shape, is undecided.
2. **Todomari-driven values.** Whether progress/spinner accepts an externally supplied
   value through a dedicated message/setter (for smoothed progress arriving as a Chakai
   msg) is undecided. Spinner starts with plain tick frames.
3. **Colour level for `view`.** Chakai v0.1.0 does not expose Kuchi's colour level to
   `view`, so apps pass an `irodori_color_level` themselves (the demo uses
   `IRODORI_COLOR_16`, or none with `NO_COLOR`). Revisit when Chakai exposes the mapping
   (Chakai Open item, M1).
4. **Irodori truncate in M1.** The M0 clip is local (see Decisions). Whether M1 swaps it
   for `irodori_truncate` (Irodori >= v0.2.0), and whether the ambiguous / emoji-sequence
   width differences matter, is open.
5. **Appending directly to a `ChakaiView`.** M0 renders to a caller buffer. A helper that
   appends straight to a `ChakaiView *` (saving the app's scratch buffer) is possible but
   would make the widgets link Chakai's runtime in unit tests; undecided.
6. **Mouse.** Optional per the widget contract; not part of the MVP contract.
7. **Focus handoff helpers / messages.** Only the `focused` field exists (M3).
8. **Error text.** There is no `ishidatami_strerror` yet.
