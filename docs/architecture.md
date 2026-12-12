# Ishidatami - Architecture

## Suggested layout

```text
ishidatami/
  include/ishidatami/
    list.h
    viewport.h
    input.h
    progress.h
    confirm.h
  src/
    list.c
    viewport.c
    input.c
    progress.c
    confirm.c
  tests/
    fakes/
      chakai_fake.h
      chakai_fake.c
  examples/settings_screen.c
  cmake/
    Dependencies.cmake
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

Same pattern for the other four.

---

## Best approaches

1. **Ship fewer, finish them** — five solid stones beat twenty half ports.
2. **Retained state** — matches Chakai; avoid rebuilding widgets ad hoc each frame without clear ownership.
3. **Clip is mandatory** — widgets must respect `w,h` via Irodori truncate.
4. **Focus is explicit** — do not steal keys when unfocused.
5. **Composition over inheritance** — settings screen is plain C structs side by side.
6. **Snapshot tests** — render output bit-rots fastest without goldens.
7. **Spinner starts with simple tick frames** — smoothed values from Todomari, if an app uses it, arrive as Chakai messages (Ishidatami does not link Todomari).

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Umbrella vs per-widget headers | Convenience vs clear deps |
| stb single-header widgets | Copy-paste embed vs clearer static lib for MSVC apps |
| Mouse | Hit targets via apps/Toi registering reported regions in Ryouiki; keyboard-only MVP is enough |
| Immediate mode | Faster prototypes; diverges from Chakai mental model |
