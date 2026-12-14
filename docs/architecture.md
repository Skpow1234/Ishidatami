# Ishidatami - Architecture

## Layout

Layout; entries marked `(M0)` exist in v0.1.0, `(M1)` in v0.2.0 (v0.2.1 changes
only `internal.h`, the list / confirm headers and the tests), `(M2)` in v0.3.0, the rest arrive with the
milestone in brackets.

```text
ishidatami/
  include/ishidatami/
    ishidatami.h      (M0)  core: version macros, limits, IshidatamiError
    list.h            (M0)
    confirm.h         (M0)
    input.h           (M1)  caller-buffer text entry
    viewport.h        (M1)  scrollable multi-line text
    progress.h        (M2)  determinate bar, no update
    spinner.h         (M2)  tick-driven, includes chakai/chakai.h
  src/
    list.c            (M0)
    confirm.c         (M0)
    internal.h        (M0)  shared sanitizer (with left skip) over Irodori's truncate / fit / pad (v0.2.1), row / output helpers, header-only, not installed
    input.c           (M1)
    viewport.c        (M1)
    progress.c        (M2)
    spinner.c         (M2)
  tests/
    fakes/
      chakai_fake.h   (M0)  scripted message driver (replaces Chakai's loop behavior only)
      chakai_fake.c   (M0)
    ishidatami_test.h (M0)  tiny assert helper
    pty_harness.h     (M1)  shared pseudo-terminal harness of the integration tests
    view_check.h      (M2)  parses a view's "ESC[r;cH" rows for the progress / spinner / compose tests
    check_no_raw_vt.cmake (M2)  fails when a file spells an escape; run on settings_all.c
    test_*.c          (M0, M1, M2)  unit cases; test_settings_pty.c, test_notes_pty.c and test_settings_all_pty.c are the integration tests
  examples/settings_screen.c  (M0: list + confirm)
  examples/notes_screen.c     (M1: input + viewport)
  examples/settings_all.c     (M2: list + input + viewport + progress + spinner + confirm, no raw VT)
  cmake/
    Dependencies.cmake  (M0)
  .github/workflows/ci.yml (M0)
  docs/
  CMakeLists.txt
  CHANGELOG.md
  Containerfile
  .gitignore
  README.md
```

Public API and versioning promises: [contract.md](contract.md). Upstream dependencies:
[relations.md#requires](relations.md#requires).

---

## Widget contract

Every stone must:

1. Own or clearly borrow its state
2. Accept messages (key; mouse optional; tick if needed)
3. Render into a clipped region `(x, y, w, h)`
4. Expose focus / blur if it takes keyboard
5. Never call `printf` / Win32 console APIs / POSIX tty APIs

### API sketch (list example)

Original sketch (before M0):

```c
typedef struct {
    const char **items;
    int count;
    int cursor;
    int offset;
    bool focused;
} IshidatamiList;

void ishidatami_list_update(IshidatamiList *l, const ChakaiMsg *msg);
void ishidatami_list_view(const IshidatamiList *l,
                          int x, int y, int w, int h,
                          void *out_buf);
```

As built in M0 (reasons in [contract.md](contract.md#decisions-made-in-m0)): `update`
returns an event, and `view` renders an ANSI string into a caller buffer
(`char *dst, size_t dst_sz`, with a size query and all-or-nothing output, like Irodori)
and takes the Irodori colour level. The app appends that string to its Chakai view with
`chakai_view_append`.

```c
IshidatamiListEvent ishidatami_list_update(IshidatamiList *l, const ChakaiMsg *msg);
int ishidatami_list_view(const IshidatamiList *l, int x, int y, int w, int h,
                         irodori_color_level level, char *dst, size_t dst_sz);
```

Same pattern for the other widgets (`confirm` exists in M0, `input` and `viewport` in M1, `progress`
and `spinner` in M2). Two differences: the progress has no `update` (the app sets the value), and the
spinner's `update` cannot return a command, so the app asks for the next tick with
`ishidatami_spinner_tick_cmd` after an `ADVANCED` event (see [contract.md](contract.md#decisions-made-in-m2)).

---

## Best approaches

1. **Ship fewer, finish them** — five solid stones beat twenty half ports.
2. **Retained state** — matches Chakai; avoid rebuilding widgets ad hoc each frame without clear ownership.
3. **Clip is mandatory** — widgets must respect `w,h`; since v0.2.1 the right edge is cut by Irodori (`irodori_truncate` / `irodori_fit` / `irodori_pad`, Irodori >= v0.2.0); only sanitizing and the viewport's left-edge skip stay local (v0.1.0 and v0.2.0 clipped per character with `irodori_width`).
4. **Focus is explicit** — do not steal keys when unfocused.
5. **Composition over inheritance** — settings screen is plain C structs side by side.
6. **Snapshot tests** — render output bit-rots fastest without goldens.
7. **Spinner starts with simple tick frames** (done in M2: ASCII, Braille or custom frames, one tick id, re-armed after every frame) — smoothed values from Todomari, if an app uses them, arrive as Chakai messages (Ishidatami does not link Todomari).

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Umbrella vs per-widget headers | Convenience vs clear deps (M0: per-widget headers plus a small core header, see [contract.md](contract.md#decisions-made-in-m0)) |
| stb single-header widgets | Copy-paste embed vs clearer static lib for MSVC apps |
| Mouse | Hit targets via apps/Toi registering reported regions in Ryouiki; keyboard-only MVP is enough |
| Immediate mode | Faster prototypes; diverges from Chakai mental model |
| String view output vs writing into `ChakaiView` | A caller buffer keeps widgets unit-testable without Chakai's runtime; the app pays one scratch buffer and one `chakai_view_append` |
