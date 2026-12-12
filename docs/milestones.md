# Ishidatami - Milestones

## Milestones

### M0 — List + Confirm
- [ ] List selection (up/down/enter)
- [ ] Confirm modal
- [ ] Example: pick item → confirm

### M1 — Input + Viewport
- [ ] Single-line input (UTF-8 basic)
- [ ] Viewport scroll
- [ ] Clip + Irodori truncate verified

### M2 — Progress / spinner
- [ ] Determinate bar
- [ ] Spinner frames on Chakai tick
- [ ] Settings screen using all five

**Exit:** settings-style UI with **zero** raw VT in app code.

### M3 — Polish
- [ ] Focus handoff helpers (or Ryouiki integration)
- [ ] Golden snapshots per widget
- [ ] Document keyboard map per widget

---

## Success metrics

1. Settings example imports only Ishidatami + Chakai + Irodori (+ Kuchi at `main`).
2. All five widgets keyboard-usable without mouse.
3. Render goldens pass on CI.
4. New widget proposals rejected until M2 exit is green.
