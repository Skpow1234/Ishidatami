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
  examples/settings_screen.c
  CMakeLists.txt
  README.md
```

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

1. **Ship fewer, finish them** — six solid stones beat twenty half ports.
2. **Retained state** — matches Chakai; avoid rebuilding widgets ad hoc each frame without clear ownership.
3. **Clip is mandatory** — widgets must respect `w,h` via Irodori truncate.
4. **Focus is explicit** — do not steal keys when unfocused.
5. **Composition over inheritance** — settings screen is plain C structs side by side.
6. **Snapshot tests** — render output bit-rots fastest without goldens.
7. **Spinner may use Todomari later** — start with simple tick frames.

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Umbrella vs per-widget headers | Convenience vs clear deps |
| stb single-header widgets | Copy-paste embed vs clearer static lib for MSVC apps |
| Mouse | Nice with Ryouiki; keyboard-only MVP is enough |
| Immediate mode | Faster prototypes; diverges from Chakai mental model |
