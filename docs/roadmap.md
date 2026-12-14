# Ishidatami - Roadmap

Backlog of features planned **beyond** the current milestones M0-M3 (see
[milestones.md](milestones.md); tags and numbering are unchanged). **Nothing here is a promise:**
no item has a date, a tag or a guaranteed place in any release. Items move into a milestone only
through a change to [milestones.md](milestones.md), and public API additions follow
[contract.md](contract.md#versioning).

The ground rule of [overview.md](overview.md) still holds: finish what exists before adding to the
catalog, and no widget touches the console (no raw VT, no tty calls). A feature that cannot be built
without a new upstream capability says so in the **Needs** column.

## How to read the tables

| Column | Meaning |
|--------|---------|
| Needs | Upstream repo and the minimum tag. `none` = buildable on today's pins (Chakai v0.2.0, Irodori v0.2.0). `TBD` = the upstream capability does not exist yet, so no tag can be named |
| Priority | P1 = most useful for a mature widget set, P2 = useful, P3 = nice to have |
| Status | **Planned** = intended, shape mostly clear. **Idea** = shape or need still unclear |

Items marked *(found in review)* were not in the original feature list; they came out of reading the
contract's Open items, the architecture and the headers.

## Shipped (for reference)

| Widget | Since | Notes |
|--------|-------|-------|
| List | v0.1.0 (M0) | Selection, scrolling, optional wrap, vim keys |
| Confirm | v0.1.0 (M0) | Modal yes/no, answered-once |
| Input | v0.2.0 (M1) | Single line, UTF-8 caret by cluster, `max_chars`, placeholder, horizontal scroll |
| Viewport | v0.2.0 (M1) | Vertical and horizontal scroll of borrowed text |
| Progress | v0.3.0 (M2) | Determinate bar (ASCII / BLOCKS), label, percent |
| Spinner | v0.3.0 (M2) | Tick-driven frames (ASCII / Braille / custom) |

Still planned inside M3 (not repeated below): basic focus handoff helpers or region reporting, golden
snapshots per widget, a keyboard map per widget.

---

## Text area

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Multi-line text area (core) | Caller-buffer multi-line editor: Up/Down, Enter inserts a newline, vertical scroll, placeholder, `max_lines` / `max_chars`. The multi-line half of the input work (contract Open item 10) | none | P1 | Planned |
| Soft wrap | Wrap long logical lines at the region width by cluster / display width, caret and scroll follow the wrapped rows | none | P1 | Planned |
| Line numbers | Optional gutter, width follows the largest number, clipped like any column | none | P2 | Planned |
| Undo / redo | Bounded edit history (ring of edit records), Ctrl+Z / Ctrl+Y; coalesces typing runs | none | P2 | Planned |
| Selection | Shift+arrows, select all, delete / replace selection; selection style | none | P1 | Planned |
| Paste | Insert pasted text in one step, sanitized like all widget text; shared with the input | Chakai: bracketed-paste message, TBD | P1 | Planned |
| Word-wise motion | Ctrl+Left/Right, Ctrl+Backspace/Delete; word boundaries by cluster class | none | P1 | Planned |
| Cursor blink | Blink the caret on ticks (see Timers and cursor below) | Chakai: tick (>= v0.2.0) | P3 | Idea |
| Editing keymap per mode | Choice of key profiles (default, vim-like movement) without forking `update` *(found in review)* | none | P3 | Idea |

## Text input extras

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Echo modes / password | Normal, masked (fixed glyph), none; the buffer is wiped on clear / destroy / submit (see [security.md](security.md)) | none | P1 | Planned |
| Suggestions / autocomplete | Caller-supplied candidates; ghost text for the best match, Tab accepts, optional cycling | none | P2 | Planned |
| Word-wise Ctrl+Left/Right | Jump by word; Ctrl+W already deletes a word | none | P1 | Planned |
| Selection and clipboard paste | Shift+motion selection; paste arrives as a message, the widget never reads a clipboard itself | Chakai: bracketed-paste message, TBD | P1 | Planned |
| Validation callback | Caller function checks the buffer after each edit; the widget exposes valid / invalid for styling (error style) | none | P2 | Planned |
| Input history | Up/Down walks a caller-owned list of earlier entries; restores the draft | none | P2 | Planned |
| Full grapheme-cluster caret | ZWJ emoji, flags, Hangul jamo (today: base + zero-width marks) *(found in review)* | Irodori: cluster segmentation, TBD | P3 | Idea |
| IME / composition | Show preedit text at the caret *(found in review)* | Chakai: composition messages, TBD | P3 | Idea |
| Masked / formatted fields | Fixed-pattern entry such as dates or codes, with literal separators skipped by the caret *(found in review)* | none | P3 | Idea |
| Number input (stepper) | Integer / decimal with min, max and step on Up/Down *(found in review)* | none | P3 | Idea |

Already shipped and not planned again: character limit (`max_chars`), horizontal scroll.

## Table

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Columns and header | Fixed / flexible widths, left / center / right alignment, header row that stays when scrolling | none | P1 | Planned |
| Row selection and scrolling | Cursor row, PageUp/PageDown, Home/End, scroll window; same events as the list | none | P1 | Planned |
| Truncation with ellipsis | Per-cell cut by display width using Irodori's fit (default ellipsis decision: contract Open item 4) | Irodori >= v0.2.0 | P1 | Planned |
| Sort indicator | Header marker for sort column and direction; the app sorts, the widget only shows it | none | P2 | Planned |
| Cell styles | Per-column and per-cell style, selected-row style, zebra rows | Irodori >= v0.2.0 | P2 | Planned |
| Mouse click select | Click selects a row, wheel scrolls (see Mouse and focus) | Chakai: mouse messages, TBD | P3 | Idea |
| Multi-row selection | Marked rows with a checkmark column, shared with list multi-select *(found in review)* | none | P2 | Idea |
| Horizontal scroll | Tables wider than the region scroll by column *(found in review)* | none | P3 | Idea |
| Column resize / hide | Caller-driven resize and visibility; no drag until mouse exists *(found in review)* | none | P3 | Idea |
| Footer / summary row | Fixed last row for totals or status *(found in review)* | none | P3 | Idea |

## List upgrades

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Filtering | Fuzzy match over item text, highlight of the matched characters, filtered cursor mapped back to the source index | none | P1 | Planned |
| Pagination | Page indicator as dots or arabic ("2/7"), PageUp/PageDown by page | none | P2 | Planned |
| Item descriptions | Two-line items (title + dimmed description), height-aware scrolling | none | P1 | Planned |
| Item render callback | Caller function draws one item (replaces the string-array source); keeps the clip guarantee | none | P1 | Planned |
| Multi-select | Checkmarks, Space toggles, select all / none, selected-set query | none | P1 | Planned |
| Status messages | Transient one-line message under the list ("3 selected", "copied") | none | P3 | Idea |
| "No items" view | Configurable empty text instead of a blank region | none | P1 | Planned |
| Help line | Short key hint under the list, fed by the help widget | none | P2 | Planned |
| Infinite scroll / lazy items | Item count and items come from a callback; the widget asks for what is visible; a "load more" event near the end | none | P2 | Planned |
| Reordering | Move the selected item up / down (Alt+Up/Down) and report the move; the app owns the array | none | P3 | Idea |
| Grouped list | Section headers that cannot be selected, plus separators and disabled items *(found in review)* | none | P2 | Planned |
| Type-ahead jump | Typing a prefix jumps to the first match, without a full filter bar *(found in review)* | none | P3 | Idea |

## Search bar

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Filterable search bar | One reusable text-filter component (prompt, query, match count, Enter / Esc events) usable by list, table and viewport, built on the input | none | P1 | Planned |
| Match engine | Shared matcher (fuzzy and plain substring, case rule) returning match positions for highlighting *(found in review)* | none | P1 | Planned |
| Command palette | Search bar over an overlay list of actions, run through the keymap table *(found in review)* | Needs overlays below | P3 | Idea |

## Viewport upgrades

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Soft wrap | Wrap lines at the region width; scroll offsets in wrapped rows (contract Open item 11) | none | P1 | Planned |
| Line numbers | Optional gutter | none | P2 | Planned |
| Scrollbar | Position indicator column (track + thumb), ASCII and block glyphs | none | P1 | Planned |
| Mouse wheel | Wheel scrolls by lines (see Mouse and focus) | Chakai: mouse messages, TBD | P2 | Idea |
| Search highlight | Highlight matches from the search bar, next / previous match jumps | Search bar above | P2 | Planned |
| Follow-tail mode | A flag that keeps the view at the end while text grows, released by any manual scroll (today: `scroll_to(v, INT_MAX, ...)`) | none | P1 | Planned |
| High-performance scroll regions | Scroll the terminal region instead of repainting every row for very large texts | Chakai / Irodori: scroll-region support, TBD | P3 | Idea |
| Cluster-aware left edge | Horizontal scroll never cuts a cluster at the left edge (contract Open item 4) | Irodori: skip-columns function, TBD (or a local cluster scan) | P2 | Planned |
| Line-start index | Index of line starts to avoid the O(n) walk per frame for very large texts (contract Open item 11) *(found in review)* | none | P2 | Planned |
| Tab expansion | Expand TABs to a tab stop instead of dropping them (contract Open item 11) *(found in review)* | none | P2 | Planned |
| Go to line | Jump to a line number from a small prompt *(found in review)* | Search bar above | P3 | Idea |

## Paging, help and key bindings

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Paginator | Stand-alone page state and indicator (dots / arabic) reused by list, table and apps | none | P2 | Planned |
| Help widget | Renders the active key bindings: one-line short form and multi-column full form, truncated by width | none | P1 | Planned |
| Key-binding table type | A bindings struct (keys, help text, enabled flag); `update` matches a message against it; enable / disable per binding hides it from help | none | P1 | Planned |
| Per-widget default keymaps | Every widget publishes its keys as a binding table (builds on the M3 keyboard map docs) *(found in review)* | none | P2 | Planned |
| User rebinding | App replaces a widget's bindings at run time; conflict check between bindings *(found in review)* | none | P3 | Idea |

## Navigation and structure

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| File picker | Directory browsing through a caller-supplied listing callback (the widget never touches the file system), extension filters, hidden toggle, permissions column, current directory, select file or directory, jump keys | none | P2 | Idea |
| Tree view | Expand / collapse nodes, nested selection, indent guides; node source via callbacks | none | P2 | Planned |
| Tabs / tab bar | Tab headers with active marker, Left/Right and number keys, overflow truncation; content stays app-owned | none | P2 | Planned |
| Breadcrumbs | Path-like header with separators, truncated from the left by width | none | P3 | Idea |
| Status bar | One-line bar: left, center and right segments, each clipped by width | none | P2 | Planned |
| Popup menu | Small list opened over the frame with a title and shortcuts *(found in review)* | Overlays below | P3 | Idea |

## Overlays and notices

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Modal / dialog | Generic framed dialog with title and body, built from the confirm's frame (today confirm is the only modal) | none | P1 | Planned |
| Overlay compositing | Draw a widget over a region of an existing frame, with an optional dimmed background; the first design question is where compositing lives (see Open questions) | Irodori: region compositing, TBD | P1 | Idea |
| Toast / notification | Short message that expires on a tick, stackable, with levels | Chakai: tick (>= v0.2.0) | P2 | Planned |
| Dialog variants | Alert (one button), prompt (input inside a modal), N-button choice *(found in review)* | Modal above | P2 | Planned |
| Banner | Persistent info / warning / error line at the top of a screen *(found in review)* | none | P3 | Idea |

## Timers and cursor

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Timer | Countdown driven by ticks, formatted `mm:ss`, emits an event at zero | Chakai: tick (>= v0.2.0) | P2 | Planned |
| Stopwatch | Count-up on ticks, start / stop / reset, formatted | Chakai: tick (>= v0.2.0) | P2 | Planned |
| Cursor blink widget | Reusable blink state (on / off phase on a tick id) used by input and text area | Chakai: tick (>= v0.2.0) | P3 | Idea |
| Terminal cursor control | Show / hide / shape the terminal cursor so the input need not park it (contract Open item 9) *(found in review)* | Chakai: cursor command, TBD | P2 | Idea |
| Drift-free ticks | Repeating ticks or a timestamp for steady spinner / timer rates (contract Open item 14) *(found in review)* | Chakai: repeating ticks or timestamp, TBD | P2 | Idea |

## Spinner and progress

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Spinner frame sets | More built-in sets (dots, line, arrows, growing bar, pulse) | none | P3 | Planned |
| Spinner with label | Text before / after the glyph with the same clip rules | none | P2 | Planned |
| Several spinners per tick id | One tick drives many spinners so a screen needs one id, not one per spinner (contract Open item 14) | none | P2 | Planned |
| Indeterminate progress bar | A block that moves back and forth, on its own tick or a caller-set phase (contract Open item 13) | Chakai: tick (>= v0.2.0) | P2 | Idea |
| Progress with spring animation | Eased value changes; the widget accepts a target and a smoothed value, the smoothing comes from Todomari through the app (no link, see [relations.md](relations.md#layering-rules)) | none (optional Todomari glue in the app) | P3 | Idea |
| Multi-segment / stacked progress | Several coloured segments in one bar (for example done / running / failed) | none | P2 | Planned |
| ETA / rate text | "12 / 40, 3.1/s, 00:09 left"; the app supplies time, the widget formats | none | P2 | Planned |
| Custom glyph set / vertical bar | App-chosen fill glyphs and a vertical orientation (contract Open item 15) *(found in review)* | none | P3 | Idea |
| Step progress | "Step 3 of 7" with a short list of step states *(found in review)* | none | P3 | Idea |

## Selection primitives and text

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Select / multi-select | Single and multiple choice among a small set; Toi consumes it | none | P1 | Planned |
| Radio group | One-of-N with a marker; Toi consumes it | none | P1 | Planned |
| Checkbox | Boolean with label and tri-state option | none | P1 | Planned |
| Toggle | On / off switch with labels | none | P2 | Planned |
| Label / paragraph | Static text with wrapping, alignment and style; the base of other widgets' text drawing | none | P1 | Planned |
| Key-value / description list | Aligned pairs, key column width by the longest key, wrapped values | none | P2 | Planned |
| Button | Focusable button with an activate event *(found in review)* | none | P2 | Planned |
| Slider | Integer range with step and keys *(found in review)* | none | P3 | Idea |
| Date / time picker | Calendar grid and time fields *(found in review)* | none | P3 | Idea |

## Data visualization

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Sparkline | One-row trend from an integer array using block glyphs | Irodori >= v0.2.0 | P3 | Idea |
| Bar chart | Horizontal / vertical bars with labels, scaled to the region | Irodori >= v0.2.0 | P3 | Idea |
| Gauge | Single value on a scale with min / max labels | none | P3 | Idea |
| Threshold meter | Gauge or bar that changes colour at set thresholds (OK / warn / critical) *(found in review)* | none | P3 | Idea |

## Content views

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Log / console widget | Append-only ring buffer with a line cap, follow mode, level styles; a viewport specialisation | none | P1 | Planned |
| Rendered text view hook | A viewport that shows pre-rendered ANSI output from a separate renderer (Ishidatami never parses markup itself) | Styled-text clipping below | P2 | Idea |
| Styled-text clipping | Clip, skip and truncate strings that already contain colour sequences without cutting inside one; today the sanitizer drops control characters *(found in review)* | Irodori: ANSI-aware width / skip, TBD | P2 | Idea |
| Hyperlink text | Mark text as a link for terminals that support it *(found in review)* | Irodori / Chakai: link support, TBD | P3 | Idea |

## Mouse and focus

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Mouse support for all widgets | Click, wheel and drag-select on every widget once the runtime delivers mouse messages (contract Open items 6 and 12) | Chakai: mouse messages, TBD | P2 | Idea |
| Focus handoff beyond M3 | Focus ring over a group of widgets, Tab / Shift+Tab order, focus-changed events (M3 only adds the basic helpers) *(found in review)* | none | P2 | Planned |
| Region reporting for Ryouiki | Each widget reports the region and content size it occupies; the app or Toi registers it in Ryouiki (M3; Ishidatami never calls Ryouiki) | none | P2 | Planned |
| Resize helpers | Minimum-size check and a "terminal too small" view for widget groups *(found in review)* | Chakai: resize message (>= v0.2.0) | P3 | Idea |

## Theming and accessibility

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Theme struct | One struct with normal / focus / blur / disabled / error styles (and selection, match, dim) applied to all widgets; per-widget style fields stay as overrides | Irodori >= v0.2.0 | P1 | Planned |
| Accessibility mode | Plain text, no animation (spinner shows a static marker), no colour-only meaning, ASCII glyphs | none | P2 | Planned |
| i18n hooks | Fixed strings (confirm labels, "no items", help) come from callbacks or tables; right-to-left is not planned | none | P2 | Planned |
| Colour-level convenience | A view overload that reads the colour level from the app's view (contract Open item 3) *(found in review)* | Chakai: runtime link, see Open questions | P3 | Idea |
| Direct append to a Chakai view | Helper that appends straight to a `ChakaiView *`, saving the caller's scratch buffer (contract Open item 5) *(found in review)* | Chakai: runtime link, see Open questions | P3 | Idea |

## Quality, tooling and 1.0

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Unified golden-snapshot helper | One test helper shared by every widget suite (compare, update on request, readable diff) | none | P1 | Planned |
| Widget gallery example | One example screen that shows every widget and its keys | none | P2 | Planned |
| API consistency review | Review of init / update / view naming, argument order, event enums and return conventions across all widgets before 1.0 (ABI-free: C source API only) | none | P1 | Planned |
| Error text | `ishidatami_strerror` (contract Open item 8) *(found in review)* | none | P3 | Idea |
| Native Windows / MSVC and real-terminal checks | Compile and test on MSVC `/W4`; check caret, glyphs and colours in real terminal emulators (not verified in M0-M2) *(found in review)* | none | P1 | Planned |
| Fuzz and property tests | Random message streams and random text against every `update` / `view` under ASan + UBSan *(found in review)* | none | P2 | Idea |
| Render benchmarks | Time and allocation budget for large lists, tables and viewports *(found in review)* | none | P3 | Idea |

---

## Open questions

1. **Where does compositing live?** Overlays and dimmed backgrounds can be a widget-level feature, an
   Irodori feature (region compositing) or a Chakai view feature. Widgets only produce strings today.
2. **Generic framework or more widgets?** Item render callbacks, bindings and the theme push towards a
   small shared layer (focus, bindings, theme, matcher). Does that stay header-only and optional, or
   does it become a core module every widget depends on?
3. **Single header or many?** The catalog may grow past what per-widget headers suit; is an umbrella
   header wanted at 1.0 ([architecture.md](architecture.md#tradeoffs))?
4. **Mouse model.** Do widgets hit-test themselves from the region the app passed, or only report
   regions for Ryouiki to hit-test? Contract Open items 1 and 6 are linked.
5. **Linking Chakai's runtime.** The colour-level overload and the direct-append helper would make the
   widgets link Chakai's runtime in unit tests (contract Open items 3 and 5). Is that acceptable, or do
   they live in an optional glue target?
6. **Default ellipsis.** A default instead of a hard cut changes every long-item golden
   (contract Open item 4); decide before the tables and list descriptions are built.
7. **Clipboard and paste.** Paste arrives as a message; copy needs an output path. Is a copy request an
   event the app handles, and does Chakai need a command for it?
8. **Text area storage.** A caller-owned flat buffer is cheap but slow for large edits; is a gap buffer
   or line array behind the same API acceptable?
9. **Scope gate.** Which items, if any, stay in a separate package (file picker, charts, date picker)
   rather than in this library?
10. **Semver for 1.0.** Which pieces of the API freeze at 1.0 and which stay marked experimental?
