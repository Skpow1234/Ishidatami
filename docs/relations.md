# Ishidatami - Relations

## Requires

| Dependency | Kind | Min version | Linked in | Used for |
|------------|------|-------------|-----------|----------|
| Chakai | hard | v0.2.0 (M1) | core | Message types (`ChakaiMsg`: key, resize, tick) the widgets' `update` accepts; the colour-level mapping (`chakai_view_color_level`) the demos use; tick host: the spinner (M2, v0.3.0) includes `chakai/chakai.h` and uses `chakai_cmd_tick` / `chakai_cmd_tick_cancel` / `chakai_cmd_none` (one-shot ticks, at most 32 pending, the message carries the tick id). The progress bar uses nothing from Chakai. M0 (list, confirm) only needs v0.1.0; M1 (input, viewport) and M2 are built and tested against v0.2.0, see [milestones.md](milestones.md) |
| Irodori | hard | v0.2.0 (since Ishidatami v0.2.1) | core | All painting: styling `irodori_render` (which degrades colours per level), width `irodori_width`, and the width-correct cut of every row (`irodori_truncate` / `irodori_fit` / `irodori_pad`, with the optional ellipsis). Ishidatami v0.1.0 and v0.2.0 were built against Irodori v0.1.0 and clipped with their own code; see [contract.md](contract.md#decisions-made-in-v021) |

Requires: Chakai >= v0.2.0 (list and confirm alone: >= v0.1.0), Irodori >= v0.2.0.

Not dependencies: Kuchi (never called directly), Todomari, Ryouiki, Toi. See
[development.md](development.md#dependencies) for how the table is wired in CMake and
[contract.md](contract.md#compatibility) for the compatibility statement.

---

## Layering rules

| May depend on | Must not |
|---------------|----------|
| The two rows in the Requires table: **Chakai** (message types, tick host), **Irodori** (painting) | **Kuchi** (never called directly); **Todomari**; **Ryouiki**; **Toi**'s form DSL internals; raw console / tty APIs |

Ishidatami does **not** link Todomari or Ryouiki. Integration with them happens only
through data that crosses the boundary:

- **Messages:** Todomari-produced values (e.g. a smoothed progress value) arrive as
  Chakai messages like any other input; Ishidatami does not know where they came from. The app
  hands the number to `ishidatami_progress_set_value`.
- **Region reporting:** widgets *report* the region they occupy so that an app or Toi can
  register it in Ryouiki. Ishidatami never calls Ryouiki. (How a widget reports its
  region is not yet decided, see Open items in [contract.md](contract.md#open-items).)

---

## Place in the stack

```text
 Toi / apps                    (informational, consumers)
    │
Ishidatami   ← you are here
    │  requires (see Requires table)
 Chakai  +  Irodori            (upstream)

 Kuchi: below Chakai only; Ishidatami never calls it.
 Todomari / Ryouiki: not linked; values arrive as Chakai msgs,
 regions are reported to the app/Toi which registers them in Ryouiki.
```

---

## Relation to other packages

Rows for consumers and non-dependencies are informational, not a promise.

| Package | Relationship |
|---------|----------------|
| **Chakai** | Upstream (Requires). Message types + tick host |
| **Irodori** | Upstream (Requires). All painting |
| **Toi** | Informational: may compose these widgets into forms |
| **Ryouiki** | Not linked. Apps/Toi may register the regions that widgets report as hit targets / focus ids |
| **Todomari** | Not linked. Smooth progress/spinner values, if an app uses Todomari, arrive as Chakai messages |
| **Kuchi** | Never called directly |
