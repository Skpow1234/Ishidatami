# Ishidatami - Relations

## Place in the stack

```text
Toi / apps
    │
Ishidatami   ← you are here
    │
 Chakai  +  Irodori
    │
  Kuchi
```

| May depend on | Must not |
|---------------|----------|
| **Chakai** (msg types), **Irodori** | Kuchi; raw console; Toi’s form DSL internals |

---

## Relation to other packages

| Package | Relationship |
|---------|----------------|
| **Chakai** | Message + tick host |
| **Irodori** | All painting |
| **Toi** | Composes these widgets into forms |
| **Ryouiki** | Optional hit targets / focus ids per widget region |
| **Todomari** | Optional smooth progress/spinner settle |
| **Kuchi** | Never called directly |
