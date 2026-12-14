# Ishidatami - Contract

What Ishidatami promises to code that includes it. Derived from the layout and API
sketch in [architecture.md](architecture.md); the additions and deviations made for
v0.1.0 are listed under [Decisions (made in M0)](#decisions-made-in-m0), those for v0.2.0
under [Decisions (made in M1)](#decisions-made-in-m1), those for v0.2.1 (Irodori v0.2.0) under
[Decisions (made in v0.2.1)](#decisions-made-in-v021), and those for v0.3.0 under
[Decisions (made in M2)](#decisions-made-in-m2).

## Public headers

| Header | Purpose | Stability | Status |
|--------|---------|-----------|--------|
| `ishidatami/ishidatami.h` | Core header: `ISHIDATAMI_VERSION_*`, view limits (`ISHIDATAMI_MAX_VIEW_WIDTH` / `_HEIGHT` / `_COORD`), `IshidatamiError`. Does **not** include the widgets | experimental | v0.1.0 |
| `ishidatami/list.h` | List widget: vertical selection (`IshidatamiList`, `ishidatami_list_init` / `_set_height` / `_update` / `_view`) | experimental | v0.1.0 |
| `ishidatami/confirm.h` | Confirm widget: modal yes/no (`IshidatamiConfirm`, `ishidatami_confirm_init` / `_reset` / `_update` / `_view`) | experimental | v0.1.0 |
| `ishidatami/input.h` | Input widget: single-line UTF-8 text in a caller buffer (`IshidatamiInput`, `ishidatami_input_init` / `_set_width` / `_set_text` / `_update` / `_view`) | experimental | v0.2.0 |
| `ishidatami/viewport.h` | Viewport widget: scrollable multi-line text (`IshidatamiViewport`, `ishidatami_viewport_init` / `_set_text` / `_set_size` / `_scroll_to` / `_update` / `_view`) | experimental | v0.2.0 |
| `ishidatami/progress.h` | Progress widget: determinate bar (`IshidatamiProgress`, `ishidatami_progress_init` / `_set_value` / `_set_total` / `_percent` / `_view`); no `update` | experimental | v0.3.0 |
| `ishidatami/spinner.h` | Spinner widget: indeterminate activity indicator driven by one Chakai tick id (`IshidatamiSpinner`, `ishidatami_spinner_init` / `_set_frames` / `_set_custom_frames` / `_frame_count` / `_start` / `_stop` / `_update` / `_tick_cmd` / `_view`). Includes `chakai/chakai.h` for `ChakaiMsg` / `ChakaiCmd` | experimental | v0.3.0 |

Each widget follows the same `update` / `view` pattern as the list. Include the
per-widget headers you use (plus `ishidatami.h` for the shared codes, which they include
for you). Everything under `src/` (including `src/internal.h`) is internal and not
installed.

---

## Versioning

- Tag scheme (same in every Foundation repo): M0 -> `v0.1.0`, M1 -> `v0.2.0`,
  M2 -> `v0.3.0`, M3 -> `v0.4.0`. A change between milestones that adds no milestone feature and
  breaks nothing (a dependency bump, an internal swap) is a patch tag (`v0.2.1`, see
  [Decisions (made in v0.2.1)](#decisions-made-in-v021)).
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
| Input (`ishidatami_input_*`, `IshidatamiInput`) | experimental | M1; UTF-8 cluster rules, key map, the caret / terminal-cursor behaviour and buffer bounds may change |
| Viewport (`ishidatami_viewport_*`, `IshidatamiViewport`) | experimental | M1; text is borrowed, no wrapping; the line / column model may change |
| Progress (`ishidatami_progress_*`, `IshidatamiProgress`) | experimental | M2; integer value / total, rounding down, layout priority and glyph sets may change |
| Spinner (`ishidatami_spinner_*`, `IshidatamiSpinner`) | experimental | M2; needs Chakai tick (Chakai >= v0.2.0); the start / update / tick_cmd / stop protocol and frame sets may change |
| Focus / blur helpers | experimental | M0 only has the `focused` field; handoff helpers are planned for M3 |
| Region reporting | experimental | No hook in v0.1.0, see Open items |
| Keyboard maps per widget | experimental | Listed under Decisions for M0 (list, confirm) and M1 (input, viewport); the consolidated documentation is an M3 item |
| Anything under `src/`, per-widget object libs | internal | No compatibility promise |

---

## Conventions

- **Prefix:** public symbols use `ishidatami_` (functions) and `Ishidatami` (types);
  macros use `ISHIDATAMI_`.
- **Ownership / lifetime:** each widget owns or clearly borrows its state. `items`
  (list), `prompt` / labels (confirm), `placeholder` (input) and `text` (viewport) are
  borrowed (`const char *`): the caller keeps them alive for as long as the widget uses
  them. The input's text buffer is borrowed too, but writable: the caller lends `buf` / `cap`
  and the widget edits it in place. Widgets do not free caller memory and never allocate.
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
  Requires table stays at Irodori >= v0.1.0 for M0. *(Superseded in v0.2.1: the clip is now Irodori's, see [Decisions (made in v0.2.1)](#decisions-made-in-v021).)*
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
  information. *(M0 wording, superseded in v0.2.1: Irodori v0.1.0 did not degrade colours and
  omitted a colour the level could not express; since Irodori v0.2.0 `irodori_render` degrades
  the style, see [Decisions (made in v0.2.1)](#decisions-made-in-v021).)*
- **Dependencies in CMake.** `cmake/Dependencies.cmake` declares and makes available
  **Irodori first, then Chakai**. FetchContent keeps the first declaration of a name, so
  Ishidatami's `IRODORI_TAG` wins and Chakai's own (also `v0.1.0`) declaration is ignored;
  both libraries then link the single `Irodori::irodori`. Kuchi is only declared by Chakai
  (`KUCHI_TAG` of the Chakai tag), Ishidatami never calls it. If `IRODORI_TAG` and the
  Irodori tag Chakai expects ever differ, Ishidatami's pin is used for both.

## Decisions (made in M1)

Made while implementing M1 (tag v0.2.0); all stay `experimental`.
They follow the M0 design: retained struct, pure `update(state, ChakaiMsg)` returning an event,
`view(state, x, y, w, h, level, dst, dst_sz)` into a caller buffer (size query, all-or-nothing,
every row addressed absolutely and padded to `w`), width-correct clipping over `irodori_width`,
sanitized text, no hidden global state and no I/O. Everything under "Decisions (made in M0)"
(error style, view output rules, key modifiers, focus field) applies unchanged.

- **Chakai pin is v0.2.0.** `cmake/Dependencies.cmake` pins `CHAKAI_TAG` to `v0.2.0` (Irodori
  stays declared first at `v0.1.0`, which is also what Chakai v0.2.0 expects, so the single
  `Irodori::irodori` is unchanged; Kuchi comes in at Chakai's `v0.1.0`). M1 needs from it only
  what the demos use (`chakai_view_color_level`) and the extended `ChakaiMsg` (the `TICK`
  type and `id`, which input and viewport ignore). No tick or batch command is used before M2.
  `ChakaiCmd` is a union in v0.2.0; the demos still build commands with `chakai_cmd_quit`.
- **Colour level (was Open item 3).** The demos now take the level from
  `chakai_view_color_level(out)` instead of reading `NO_COLOR` themselves. The widgets still
  take an `irodori_color_level` argument (a pure `view` cannot ask Chakai), so unit tests stay
  independent of a running program.
- **Input: signatures.**

  ```c
  int  ishidatami_input_init(IshidatamiInput *in, char *buf, size_t cap);
  int  ishidatami_input_set_width(IshidatamiInput *in, int width);
  int  ishidatami_input_set_text(IshidatamiInput *in, const char *text);
  IshidatamiInputEvent ishidatami_input_update(IshidatamiInput *in, const ChakaiMsg *msg);
  int  ishidatami_input_view(const IshidatamiInput *in, int x, int y, int w, int h,
                             irodori_color_level level, char *dst, size_t dst_sz);
  ```

  Events: `NONE`, `MOVED` (caret only), `CHANGED` (text changed), `SUBMITTED` (Enter),
  `CANCELLED` (Esc). The app reads the text straight from its own buffer (`in.buf`); there is
  no getter.
- **Input: storage.** The caller lends a writable buffer (`buf`, `cap` including the NUL,
  `2 .. ISHIDATAMI_INPUT_MAX_CAP` = 4096). The widget never allocates and never writes outside
  it; a character that does not fit is dropped (event `NONE`). `max_chars` (0 = off) limits the
  number of code points. `init` clears the text; `set_text` replaces it (caret to the end) and is
  all-or-nothing: invalid UTF-8, a control character, `cap` or `max_chars` overflow are errors and
  leave the input untouched. The widget keeps the text valid UTF-8 without control characters; a
  hand-written buffer is accepted and sanitized when drawn.
- **Input: UTF-8 "basic".** The caret rests between *clusters*: one character plus the
  zero-width marks after it (combining accents), so Left / Right / Backspace / Delete step over
  "e + U+0301" as one unit. Grapheme rules beyond that (ZWJ emoji sequences, regional-indicator
  flags, Hangul jamo) are **not** implemented: such sequences are several steps. Typed
  characters other than C0 / DEL / C1 controls, surrogates and values above U+10FFFF are
  accepted; width is whatever `irodori_width` says.
- **Input: keys.** (focused; Alt-modified keys ignored, Shift allowed)

  | Keys | Effect |
  |------|--------|
  | printable character | insert at the caret |
  | Left / Right, Home / End, Ctrl+A / Ctrl+E | move the caret (by cluster / to the ends) |
  | Backspace / Delete | delete the cluster before / under the caret |
  | Ctrl+U / Ctrl+K / Ctrl+W | delete to the start / to the end / the word before the caret (blanks, then non-blanks) |
  | Enter / Esc | events `SUBMITTED` / `CANCELLED`; the text is unchanged |

  Any other key (Tab, Up, Down, PageUp / PageDown, F-keys, other Ctrl combinations) is ignored
  so the app can use it for focus. Tab and Esc are the app's to interpret; the input never
  changes `focused` itself.
- **Input: view.** Row 0 shows the text, further rows are blank. Horizontal scrolling keeps the
  caret cell visible: the app calls `set_width` (also on resize) so the scroll offset is
  retained in the struct, and `view` additionally computes the window it draws, so it is correct
  even if the app never called `set_width` (the offset is then not retained). The window also
  moves back left when deletions leave room, so no blank space is wasted. A focused input draws
  the cell under the caret (the character, or a blank at the end) in `cursor_style` (default
  reverse + cyan) and **ends its output with an absolute cursor move to the caret cell**; this
  is the only caret mark at `IRODORI_COLOR_NONE`, and it needs the terminal cursor to be
  visible. Consequence: the focused input must be appended **last** in a frame (the demo does).
  An unfocused input draws no caret, does not move the cursor and shows the *beginning* of the
  text. An empty input shows `placeholder` (dim); while focused the caret sits on its first
  character.
- **Viewport: signatures.**

  ```c
  int  ishidatami_viewport_init(IshidatamiViewport *v, const char *text);
  int  ishidatami_viewport_set_text(IshidatamiViewport *v, const char *text);
  int  ishidatami_viewport_set_size(IshidatamiViewport *v, int width, int height);
  int  ishidatami_viewport_scroll_to(IshidatamiViewport *v, int top, int left);
  IshidatamiViewportEvent ishidatami_viewport_update(IshidatamiViewport *v, const ChakaiMsg *msg);
  int  ishidatami_viewport_view(const IshidatamiViewport *v, int x, int y, int w, int h,
                                irodori_color_level level, char *dst, size_t dst_sz);
  ```

  Events: `NONE`, `SCROLLED`.
- **Viewport: content.** One borrowed NUL-terminated string, lines separated by `\n` (a
  trailing `\n` ends the last line, it does not start a new one; `""` is 0 lines). It is scanned
  once by `init` / `set_text` (lines, widest line in columns; at most
  `ISHIDATAMI_VIEWPORT_MAX_LINES` = 1,000,000 lines); `view` walks the text from the start to
  `top` each frame, which is O(size of text above the window) and fine for logs and help text
  but not for huge buffers. The caller must keep the text alive and unchanged until the next
  `set_text`. Lines are never wrapped. No line-array variant exists.
- **Viewport: scrolling.** `top` and `left` (display columns) are retained. `set_size` tells the
  widget its region so scrolling stops when the last line / column is visible; with an unknown
  size (0) the last line / column may scroll to the top / left edge. `set_text` keeps the position
  clamped to the new text; "follow the tail" is `scroll_to(v, INT_MAX, left)`. `view` clamps what
  it draws (no blank rows or columns that scrolling back would fill) without changing the state.
  Keys (focused, no Ctrl / Alt): Up / `k`, Down / `j` (1 line), PageUp / PageDown (`height`
  lines, 1 while unknown), Home / `g`, End / `G`, Left / `h`, Right / `l`
  (`ISHIDATAMI_VIEWPORT_HSTEP` = 4 columns). `focused` only gates keys; the picture does not
  change.
- **Clipping at both edges.** The clip (`src/internal.h`) now supports skipping leading columns:
  a wide character cut by the left edge is replaced by blanks for its visible columns, one cut
  by the right edge is not drawn and padded with a blank, zero-width marks follow their base
  (and vanish with it when it scrolls out), control characters are dropped (TAB and CR too: the
  viewport does not expand tabs), invalid bytes become U+FFFD. The list, confirm, input and
  viewport share this code, so they clip identically (`test_clip`).
- **Irodori truncate (Open item 4) stayed open in v0.2.0.** Irodori v0.2.0 was not tagged yet, so M1
  kept the local clip and the pin at Irodori v0.1.0. *(Resolved in v0.2.1.)*
- **Version bump.** Input and viewport are developed under `project(VERSION 0.1.0)` /
  `ISHIDATAMI_VERSION_* = 0.1.0`; the bump to 0.2.0 (CMake and header together, the configure
  check and `test_version` enforce that they agree) belongs in the release change that also
  turns `## [Unreleased]` into `## [0.2.0]` and is tagged `v0.2.0`.

---

## Decisions (made in v0.2.1)

Made while adopting Irodori v0.2.0 (target tag v0.2.1); all stay `experimental`. Everything under
"Decisions (made in M0)" and "(made in M1)" applies unchanged unless it says "superseded" below.

- **Version: v0.2.1, not v0.3.0.** The tag scheme above ties every minor to a milestone (M2 =
  v0.3.0 is the progress widget), and this change is not a milestone: it swaps the clipping
  implementation, raises the minimum Irodori, and adds one optional field per widget. The 0.x
  policy allows a minor bump to break, but nothing here has to: with the new `ellipsis` field left
  at `NULL`, every existing golden is byte-identical (see "Behaviour changes"). So it is a patch
  tag, `v0.2.1`. A consumer of v0.2.1 needs Irodori >= v0.2.0 (the dependency bump), noted in the
  Compatibility table. `project(VERSION)` and `ISHIDATAMI_VERSION_*` are prepared at 0.2.1 in the
  same change, the way M0 and M1 did it in their release changes.
- **Irodori pin is v0.2.0.** `IRODORI_TAG` moves to `v0.2.0` (still declared first, so it wins over
  Chakai's own declaration of Irodori v0.1.0; Irodori v0.2.0 only adds API, so Chakai v0.2.0 builds
  against it unchanged).
- **What Irodori now does (superseded: "Clipping approach" of M0 and "Clipping at both edges" of
  M1).** The right-edge cut of every row is `irodori_truncate` (rows without padding),
  `irodori_fit` (viewport / input rows that are padded to exactly the available width) or
  `irodori_pad` (list / confirm rows: prefix + cut text + suffix, padded to the width), all
  `IRODORI_ALIGN_LEFT`. Irodori never splits a UTF-8 sequence, a wide character, a base character
  with its combining marks, a ZWJ sequence, an emoji with a skin-tone modifier or a regional-indicator
  flag pair. `src/internal.h` no longer measures characters to decide where to cut.
- **What stays local, and why.** `ishi_sanitize()` in `src/internal.h` runs before Irodori and
  does what Irodori deliberately does not: it drops control characters (C0, DEL, C1; Irodori keeps
  them and treats ESC sequences as zero-width escapes, so text could otherwise inject escape
  sequences), replaces each invalid UTF-8 byte with U+FFFD (Irodori copies invalid bytes verbatim),
  and skips the leading columns of the viewport's horizontal scroll (Irodori only cuts at the right
  edge); a wide character cut by the left edge becomes blanks and the marks of a skipped or
  half-hidden base go with it. It also stops after `max_cols + 1` columns, so a very long line is
  never copied whole. `ishi_span_cols()` (caret and scroll arithmetic) stays local too: it counts
  the same columns as the sanitizer.
- **Left edge is per character.** Because the left skip is local, scrolling the viewport into a
  ZWJ sequence shows the rest of it (the man scrolled out of "man ZWJ woman" leaves the woman); only
  the right edge is cluster-aware. `test_clip` pins this.
- **Ellipsis (new, optional).** `IshidatamiList.ellipsis` and `IshidatamiConfirm.ellipsis`
  (`const char *`, borrowed, `NULL` by default = the hard cut of v0.1.0 / v0.2.0). When set, an item
  (list) or prompt (confirm) that does not fit ends in it, and the ellipsis counts against the width
  (Irodori's rule: text that fits is never touched; otherwise the longest run of units that fits in
  `width - ellipsis width` is kept). It is sanitized like text and limited to 16 columns. An ellipsis
  wider than the room shows only the part that fits (Irodori's choice, kept; Irodori lists
  "ellipsis vs error" as open). The list's marker (`"> "`) and the confirm buttons are never cut by
  the ellipsis. The viewport and the input have **no** ellipsis: a scrolled line shows the rest when
  scrolled, and the input's caret window must show real text.
- **Behaviour changes (all documented improvements, none in an existing golden).** (1) Clusters:
  a skin-tone emoji, a ZWJ sequence or a flag that does not fit is dropped whole and padded; the old
  per-character clip showed the bare base (or half the sequence). (2) The marks of a base character
  cut by the viewport's left edge no longer land on the blank that replaces it. (3) Styled output at
  16 / 256 colours no longer omits RGB colours: `irodori_render` degrades the style to the level
  (see next item). Differential check against the previous clip: 20,000 random strings (ASCII, CJK,
  combining marks, controls, invalid bytes, emoji, U+2026) through list, confirm, viewport and input at
  every colour level and random widths gave identical output except the 63 viewport rows of (2).
- **Colour degrading.** Replaces M0's "Irodori v0.1.0 does not degrade colours: a style colour the
  level cannot express is omitted" (see Styles). `irodori_render` calls `irodori_degrade` itself,
  so the widgets do not: RGB at 256 colours becomes the nearest palette index, RGB / indexed 16..255
  at 16 colours the nearest base colour, `IRODORI_COLOR_NONE` drops all colour and attributes; indexed
  0..15 are unchanged. The `test_list_view` golden that said "no degrade in Irodori v0.1.0: rgb
  omitted" now expects `ESC[1;30m` at 16 colours (rgb(1,2,3) is nearest to black) and
  `ESC[1;38;5;16m` at 256. `test_degrade` checks every widget.
- **Not verified.** Native Windows / MSVC unit tests run only in CI; no real terminal emulator was
  used (the pty tests drive the demos through a pseudo-terminal, and they do not use an ellipsis
  or degraded colours); the 16-colour result depends on the terminal theme (Irodori assumes the xterm
  default palette); Unicode behaviour is Irodori's (width tables of Unicode 14, "narrow" ambiguous
  width, no grapheme rules beyond the units listed above).

---

## Decisions (made in M2)

Made while implementing M2 (tag v0.3.0); all stay `experimental`. They follow the M0 design: retained
struct, `view(state, x, y, w, h, level, dst, dst_sz)` into a caller buffer (absolute rows padded to
`w`, size query, all-or-nothing, `ISHIDATAMI_ERR_ARG` / `_BUFFER` / `_STATE`), width-correct through
Irodori v0.2.0, sanitized text, no hidden global state and no I/O. Everything under the M0 / M1 /
v0.2.1 decisions applies unchanged.

- **Two widgets, two headers.** `progress.h` (determinate bar) and `spinner.h` (indeterminate,
  tick-driven). They share no state, and only the spinner needs Chakai (`ChakaiMsg`, `ChakaiCmd`, the tick
  commands), so a program that only draws bars does not include Chakai's header through Ishidatami.
  The old table row "progress.h: determinate bar + spinner" is split accordingly.
- **What "all five widgets" means.** The five widget families of the architecture are list, confirm,
  input, viewport and progress; the spinner is the indeterminate half of the fifth. `examples/settings_all.c`
  uses all six types (list, input, viewport, progress, spinner, confirm). Progress and spinner take no
  keys, so "keyboard-usable" (success metric 2) means the screen as a whole is operated from the
  keyboard through the four interactive widgets.
- **Progress: signatures.**

  ```c
  int  ishidatami_progress_init(IshidatamiProgress *p, int total);
  int  ishidatami_progress_set_value(IshidatamiProgress *p, int value);
  int  ishidatami_progress_set_total(IshidatamiProgress *p, int total);
  int  ishidatami_progress_percent(const IshidatamiProgress *p);
  int  ishidatami_progress_view(const IshidatamiProgress *p, int x, int y, int w, int h,
                                irodori_color_level level, char *dst, size_t dst_sz);
  ```

  There is **no `update`**: a progress takes no messages and has no events, because the app is the
  only one that knows how far its work is (typically in a handler of its own tick or of a worker's
  message). The fields (`glyphs`, `show_percent`, `label`, `label_width`, four styles) are public and
  set after `init`, like the list's.
- **Progress: value / total integers, not fixed-point or float.** `value` out of `total`
  (`1 .. ISHIDATAMI_PROGRESS_MAX_TOTAL` = 1,000,000,000, `value` kept in `0 .. total`). A fraction is
  expressed by picking the total (1000 = per mille, 10000 = basis points), so no float API exists
  and nothing depends on float rounding. All arithmetic is 64-bit. `set_value` clamps (negative to 0, above
  the total to the total) and still returns `ISHIDATAMI_OK`; `set_total` clamps the value to the new total.
  A hand-edited `value` outside the range is drawn clamped, not an error.
- **Progress: rounding is down.** `percent = value * 100 / total`; the bar has `value * w / total`
  whole cells (ASCII) or `value * w * 8 / total` eighths (BLOCKS). So the bar and the label never show
  more than there is, and "100%" / a full bar mean `value == total` (99.9% reads 99%, not 100%). Rounding
  to nearest was rejected because it would show 100% before the work is done.
- **Progress: look.** ASCII (default): filled `#`, empty `-`, whole cells. BLOCKS: U+2588 filled,
  U+258F .. U+2589 for 1/8 .. 7/8 of a cell, U+2591 empty (opt-in: it needs a font with block elements;
  Irodori counts them as one column). Defaults: filled = ANSI green, empty = dim, label and percent plain.
  At `IRODORI_COLOR_NONE` the glyphs and the percent text carry the information.
- **Progress: row layout.** Row 0 is `label, space, bar, space, percent`, further rows are blank. The label
  block is `label_width` columns (padded or cut, so several bars line up) or the label's own width when
  that is 0; the percent text is `"%3d%%"` (4 columns, plus its space). The bar takes everything that
  is left. In a region that is too narrow, columns are given out in this order: the bar's first column, the
  percent text (dropped when it does not fit next to that column), then the label (cut to what remains,
  dropped when fewer than 2 columns remain). The separating spaces are plain, unstyled segments.
- **Progress: indeterminate mode is not built.** The spinner is the indeterminate indicator; a
  moving-block bar would need its own tick bookkeeping, duplicating the spinner. Kept as an Open item.
- **Spinner: signatures.**

  ```c
  int  ishidatami_spinner_init(IshidatamiSpinner *s, int tick_id, int interval_ms);
  int  ishidatami_spinner_set_frames(IshidatamiSpinner *s, IshidatamiSpinnerFrames set);
  int  ishidatami_spinner_set_custom_frames(IshidatamiSpinner *s, const char *const *frames, int count);
  int  ishidatami_spinner_frame_count(const IshidatamiSpinner *s);
  int  ishidatami_spinner_start(IshidatamiSpinner *s, ChakaiCmd *out_cmd);
  int  ishidatami_spinner_stop(IshidatamiSpinner *s, ChakaiCmd *out_cmd);
  IshidatamiSpinnerEvent ishidatami_spinner_update(IshidatamiSpinner *s, const ChakaiMsg *msg);
  int  ishidatami_spinner_tick_cmd(const IshidatamiSpinner *s, ChakaiCmd *out_cmd);
  int  ishidatami_spinner_view(const IshidatamiSpinner *s, int x, int y, int w, int h,
                               irodori_color_level level, char *dst, size_t dst_sz);
  ```

  Events: `NONE`, `ADVANCED`. Defaults: ASCII frames, 80 ms (`ISHIDATAMI_SPINNER_DEFAULT_INTERVAL_MS`),
  frame ANSI cyan, idle text dim.
- **Spinner: how it asks for the next tick.** Chakai v0.2.0 ticks are one-shot (a tick command fires one
  `CHAKAI_MSG_TICK` carrying its id, no timestamp; at most `CHAKAI_MAX_TICKS` = 32 are pending; arming
  an id that is pending replaces it). `update` is pure with respect to commands (it cannot return one,
  its return value is the event), so the protocol is: `start` returns the first tick command; each
  `update` that returns `ADVANCED` is followed by `tick_cmd`, which returns the next one-shot tick of
  `interval_ms`; `stop` returns the cancel command. `tick_cmd` is the *only* place a tick is
  requested, and it answers "none" unless the spinner runs. The app should call it after `ADVANCED` only:
  re-arming after unrelated messages would keep replacing the pending tick and postpone the animation.
  The spinner owns one tick id, chosen by the app (`init`'s `tick_id`), and does not check that it is
  unique in the app. The period is `interval_ms` plus the time to handle a frame (no drift correction;
  ticks carry no timestamp).
- **Spinner: no tick leak.** A running spinner holds one pending slot of the 32. A stopped spinner never
  asks for a tick, so a tick that was already pending dies after one ignored delivery (`update` ignores
  a tick while stopped) and `stop`'s cancel removes it sooner; a tick with another id is never consumed.
  Unit tests model the pending table (arm / replace / fire / cancel) and check that it is empty one tick
  after a stop, and the pty tests check that nothing is drawn after Done or after quitting.
- **Spinner: frames.** ASCII `| / - \` (4), DOTS the Braille spinner U+280B U+2819 U+2839 U+2838 U+283C
  U+2834 U+2826 U+2827 U+2807 U+280F (10), CUSTOM: up to `ISHIDATAMI_SPINNER_MAX_FRAMES` = 64 borrowed
  strings (sanitized and clipped like any text; frames may differ in width, the frame area is as wide as
  the widest). `frame` wraps around. Switching the set shows its first frame; `stop` keeps the frame
  and `start` after a stop restarts at frame 0. A stopped spinner draws `idle` (default dim; NULL or
  "" = blanks) in the frame area, so the label does not jump; `label` follows after one plain space.
- **Setters mutate.** The M0 convention "update is the only function that mutates widget state" is
  loosened for these two: `progress_set_*` and `spinner_start` / `_stop` / `_set_*` are the app's
  explicit commands (the progress has no update at all). `view` and `tick_cmd` are still `const`.
- **Example: `settings_all.c`, zero raw VT.** One screen with a list (what to do), an input (the name), a
  viewport (the release notes), a progress bar, a spinner and a confirm ("Apply settings?"). Applying
  starts the spinner (tick id 1, 80 ms) and a work tick (id 2, 150 ms, 10 steps: each advances the
  progress by one; at the end the spinner is stopped and says "Done"). The app does not write an escape:
  static text and the blank background go through a one-row viewport, everything else is a widget's
  `view`, and the screen is appended with `chakai_view_append`. This is a CMake check, not a promise by
  convention: `tests/check_no_raw_vt.cmake` rejects `\x1b`, `\033`, `\e`, `\u001b`, `\x9b` and a literal ESC
  in the file (test `example_settings_all.no_raw_vt`, itself tested against 8 sample spellings). It
  checks the spelling in the source, not what the program prints. The demo does not send
  `ESC[2J` the way `settings_screen` does: it repaints every row with blank-viewport rows each frame.
- **`settings_screen.c` is left as it was** (list + confirm); the five-widget screen is the new
  example, so the M0 demo and its tests do not change.
- **Version bump.** `project(VERSION)` and `ISHIDATAMI_VERSION_MINOR` are 0.3.0 in the same change as
  the `[0.3.0]` changelog section; the tests do not hard-code the version (`test_version` compares with the
  CMake definitions).
- **Not verified.** Native Windows / MSVC (CI only; the unit tier includes the zero-VT script tests,
  which only need `cmake -P`); a real terminal emulator (the pty tests parse nothing visual: they
  look for exact byte sequences, for example frame `|` in cyan at row 17); the look of the Braille and
  block glyphs in any font (widths are those of Irodori's tables); timing precision (the pty tests only
  need ticks to arrive, they do not measure intervals).

---

## Compatibility
Mirrors the Requires table in [relations.md](relations.md#requires).

| Ishidatami | Chakai | Irodori |
|------------|--------|---------|
| v0.1.0 (M0) | >= v0.1.0 | >= v0.1.0 |
| v0.2.0 (M1) | >= v0.2.0 | >= v0.1.0 |
| v0.2.1 | >= v0.2.0 | >= v0.2.0 (truncate / pad / fit, colour degrading) |
| v0.3.0 (M2) | >= v0.2.0 (tick commands; the spinner needs them, the progress does not) | >= v0.2.0 |
| v0.4.0 (M3) | >= v0.2.0 | >= v0.2.0 |

M0 was built and tested against Chakai v0.1.0 and Irodori v0.1.0 exactly. M1 (v0.2.0) was built and tested
against Chakai v0.2.0 and Irodori v0.1.0 exactly (Kuchi v0.1.0 through Chakai). v0.2.1 is built and tested against
Chakai v0.2.0 and Irodori v0.2.0 exactly (Kuchi v0.1.0 through Chakai); Chakai v0.2.0 itself declares Irodori
v0.1.0, and Ishidatami's pin is the one used. v0.3.0 (M2) is built and tested against the same pins
(Chakai v0.2.0, Irodori v0.2.0, Kuchi v0.1.0 through Chakai).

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
   msg) is undecided. M2 added only the plain setter `ishidatami_progress_set_value`: an app that
   receives such a value in its own message handler passes it on; there is no widget-level message.
   The spinner uses plain tick frames.
3. **Colour level for `view`.** *Decided in M1, kept here for the remaining question.* Chakai
   v0.2.0 provides `chakai_view_color_level(out)` and the demos use it. The widgets still take
   an `irodori_color_level` argument rather than a `ChakaiView *`; whether a convenience
   overload that reads the level from the view is wanted (it would make the widgets link
   Chakai's runtime, see item 5) is undecided.
4. **Irodori truncate / pad.** *Decided in v0.2.1* (see [Decisions (made in v0.2.1)](#decisions-made-in-v021)):
   the right edge is cut by `irodori_truncate` / `irodori_fit` / `irodori_pad`; sanitizing and the
   viewport's left skip stay local. Still open: whether the left edge should become cluster-aware
   (needs either an Irodori "skip columns" function or a local cluster scan), an ellipsis for the
   viewport / input (none today, by design), and whether a *default* ellipsis (instead of the hard
   cut) is wanted before v1.0.0 (a default would change every long-item golden).
5. **Appending directly to a `ChakaiView`.** M0 renders to a caller buffer. A helper that
   appends straight to a `ChakaiView *` (saving the app's scratch buffer) is possible but
   would make the widgets link Chakai's runtime in unit tests; undecided.
6. **Mouse.** Optional per the widget contract; not part of the MVP contract.
7. **Focus handoff helpers / messages.** Only the `focused` field exists (M3).
8. **Error text.** There is no `ishidatami_strerror` yet.
9. **Terminal cursor / caret.** The focused input ends its output with a cursor move to the
   caret cell and relies on the terminal cursor being visible; Chakai v0.2.0 has no command to
   show, hide or shape the cursor, so an app cannot choose. If Chakai adds one, the input may
   stop parking the cursor (and the "append the input last" rule would go away). The behaviour
   has only been checked through a pseudo-terminal, not in a real terminal emulator.
10. **Input editing depth.** Not in M1: password masking, selection and clipboard, word-wise
    Ctrl+Left / Ctrl+Right, undo, grapheme-cluster rules beyond "base + zero-width marks"
    (ZWJ emoji, flags, Hangul jamo), IME / composition, multi-line input.
11. **Viewport extras.** Not in M1: soft wrapping, a scrollbar / position indicator,
    tab expansion (TABs are dropped), a line-array source (as the list has), follow-the-tail as
    a flag (it is `scroll_to(v, INT_MAX, ...)` after `set_text`), and an index of line starts to
    avoid the O(n) walk per frame for very large texts.
12. **Mouse wheel / click** for input and viewport (item 6 covers mouse in general).
13. **Indeterminate progress bar.** Not built in M2 (the spinner is the indeterminate indicator). A bar
    whose block moves back and forth would need either its own tick id and the spinner's re-arm
    protocol or a caller-set phase; undecided whether it is wanted.
14. **Spinner timing.** Ticks are one-shot and carry no timestamp, so the period is the interval plus the
    handling time and drifts; the app cannot ask for a fixed rate. If Chakai adds repeating ticks or a
    timestamp, the spinner may switch to them. Also open: whether the spinner should help keep its tick id
    unique in the app (it cannot see the app's other ids).
15. **Progress extras.** Not in M2: a custom glyph set, a vertical bar, an ETA / rate text, a label other
    than percent for the value, and an app-chosen percent format.