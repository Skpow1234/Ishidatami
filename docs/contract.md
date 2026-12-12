# Ishidatami - Contract

What Ishidatami promises to code that includes it. Derived from the layout and API
sketch in [architecture.md](architecture.md); nothing here adds new APIs.

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `ishidatami/list.h` | List widget: vertical selection (`IshidatamiList`, `ishidatami_list_update`, `ishidatami_list_view`) | experimental |
| `ishidatami/confirm.h` | Confirm widget: modal yes/no | experimental |
| `ishidatami/input.h` | Input widget: single-line text (UTF-8 basic) | experimental |
| `ishidatami/viewport.h` | Viewport widget: scrollable text/region | experimental |
| `ishidatami/progress.h` | Progress widget: determinate bar + indeterminate spinner (tick-driven) | experimental |

Each widget follows the same `update` / `view` pattern as the list sketch. Whether an
umbrella `ishidatami.h` also exists is undecided (see Open items); until then include the
per-widget headers. Everything under `src/` is internal.

---

## Versioning

- Tag scheme (same in every Foundation repo): M0 -> `v0.1.0`, M1 -> `v0.2.0`,
  M2 -> `v0.3.0`, M3 -> `v0.4.0`.
- **0.x policy:** all releases before 1.0.0 are 0.x; a minor bump MAY break the API.
- **v1.0.0** = the success metrics in [milestones.md](milestones.md) are met and this
  contract is declared stable.
- **Version macros:** `ISHIDATAMI_VERSION_MAJOR`, `ISHIDATAMI_VERSION_MINOR`,
  `ISHIDATAMI_VERSION_PATCH` (header location: see Open items).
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
| List (`ishidatami_list_*`, `IshidatamiList`) | experimental | Shape taken from the API sketch; closest to core, but not stable before v1.0.0 |
| Confirm | experimental | Same `update` / `view` pattern |
| Input | experimental | UTF-8 handling and buffer bounds may change |
| Viewport | experimental | |
| Progress / spinner | experimental | Needs Chakai tick (Chakai >= v0.2.0) |
| Focus / blur helpers | experimental | Planned for M3 (handoff helpers) |
| Region reporting | experimental | Not yet designed, see Open items |
| Keyboard maps per widget | experimental | Documented in M3 |
| Anything under `src/`, per-widget object libs | internal | No compatibility promise |

---

## Conventions

- **Prefix:** public symbols use `ishidatami_` (functions) and `Ishidatami` (types);
  macros use `ISHIDATAMI_`.
- **Ownership / lifetime:** each widget owns or clearly borrows its state. In the
  sketch, `items` is borrowed (`const char **`): the caller keeps it alive for as long
  as the widget uses it. Widgets do not free caller memory.
- **Update / view split:** `update` is the only function that mutates widget state;
  `view` takes `const` state and renders into a clipped region `(x, y, w, h)`.
- **Painting:** all painting goes through Irodori; widgets must respect `w,h`.
- **Error handling:** widgets are total over their inputs: malformed or unexpected
  messages are ignored, never fatal. Bounded buffers (e.g. input length) are enforced
  by the widget. Exact error-return style for fallible calls is TBD (Open items).
- **Thread safety:** none. A widget must be used from the single thread that runs the
  Chakai update/view loop.
- **No hidden global state, no console I/O:** no `printf`, Win32 console or POSIX tty
  calls; no static mutable state.
- **Static library only:** source compatibility between tags per the 0.x policy; no ABI
  promise.

---

## Compatibility

Mirrors the Requires table in [relations.md](relations.md#requires).

| Ishidatami | Chakai | Irodori |
|------------|--------|---------|
| v0.1.0 (M0) | >= v0.1.0 | >= v0.1.0 |
| v0.2.0 (M1) | >= v0.1.0 | >= v0.2.0 (truncate verification, see Open items) |
| v0.3.0 (M2) | >= v0.2.0 (tick commands) | >= v0.2.0 |
| v0.4.0 (M3) | >= v0.2.0 | >= v0.2.0 |

Release notes: see [CHANGELOG.md](../CHANGELOG.md).

---

## Open items

Not decided yet; flagged here, not resolved:

1. **Region-reporting hook.** The API sketch has no way for a widget to report its
   region (`view` receives `x, y, w, h` from the caller, so the caller already knows the
   rectangle it passed). Whether a dedicated hook is needed (so apps/Toi can register
   widget regions in Ryouiki), and its shape, is undecided.
2. **Todomari-driven values.** Whether progress/spinner accepts an externally supplied
   value through a dedicated message/setter (for smoothed progress arriving as a Chakai
   msg) is undecided. Spinner starts with plain tick frames.
3. **Irodori version for M0 clipping.** `view` must truncate/clip via Irodori, but
   Irodori's width-correct truncate lands in Irodori M1 (v0.2.0). Whether M0 (v0.1.0)
   can clip with Irodori v0.1.0 alone is TBD; if not, the M0 minimum becomes v0.2.0.
4. **Umbrella header and version macros location.** Per-widget headers vs `ishidatami.h`
   is open (see `tech-stack.md`); the main public header that carries the
   `ISHIDATAMI_VERSION_*` macros is therefore not fixed.
5. **Output type.** `view` in the sketch writes to `void *out_buf`; the concrete type
   (Irodori buffer, string builder) and whether `view` returns a string are undecided. Note: Kuchi v0.1.0 presents an ANSI string, so a string result is the likely fit.
6. **Mouse.** Optional per the widget contract; not part of the MVP contract.
7. **Error return style** for fallible calls (e.g. input buffer full).
