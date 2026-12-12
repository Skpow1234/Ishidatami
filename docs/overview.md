# Ishidatami

**石畳** — *stone pavement / paving stones*  
Retained widget library for the Chakai Stack. C17 static library.

Inspiration (ideas only, not an API clone): **Bubbles** — reusable TUI
components. **Ishidatami** is a path of finished stones you walk on: few
widgets, fully laid, not a quarry of half-cut rocks.

---

## What we are building

A **small retained-widget set** that:

1. Owns or clearly borrows widget state
2. Accepts Chakai-shaped messages (key; mouse optional)
3. Renders into a clipped region `(x, y, w, h)` via **Irodori**
4. Exposes focus / blur when it takes keyboard input
5. **Never** talks to the console (**Kuchi** is below Chakai only; Ishidatami never calls it)

Ishidatami is an independent repo: clone it alone and it builds and unit-tests. It is
consumed by pinning a git tag. What it requires from upstream is listed in
[relations.md](relations.md#requires).

### MVP widget set (only these)

| Widget | Role |
|--------|------|
| **List** | Vertical selection |
| **Viewport** | Scrollable text/region |
| **Input** | Single-line text |
| **Progress / spinner** | Determinate + indeterminate |
| **Confirm** | Modal yes/no |

Resist adding tables, file pickers, markdown viewers, etc. until these five are
boring.

### In scope (MVP → v1)

- State structs + `update` / `view` helpers per widget
- Focus flag where needed
- Clip-aware rendering
- Composition example: settings-style screen

### Out of scope (early)

- Direct `printf` / Win32 console / POSIX tty
- Forms engine (**Toi** builds on these stones)
- Motion math (Todomari values, if an app uses them, arrive as Chakai messages; Ishidatami does not link Todomari)
- Full mouse matrix (apps/Toi may register widget regions in Ryouiki; Ishidatami does not link Ryouiki)
- Cloning Bubbles package APIs or names

---

## Summary

| Question | Answer |
|----------|--------|
| What is Ishidatami? | **Five retained widgets**, paved carefully |
| MVP set? | List, viewport, input, progress/spinner, confirm |
| Hardest parts? | Input UTF-8, clipping, focus discipline |
| Rule? | No console calls; finish before expanding catalog |
