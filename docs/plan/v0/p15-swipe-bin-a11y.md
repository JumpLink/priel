# P15 — `PrielSwipeBin` accessibility

Status: done 2026-11-26
Executor: `paid-sonnet` · Needs: P14 · Unblocks: P16

**Goal.** The per-widget accessibility checklist of concept §11 as tests. The roles, names and
announcement strings are in `docs/design/swipe-bin.md`; this phase asserts them and adds none.

## Files

`tests/a11y-swipe-bin.c` (suite `a11y`), `src/priel-announce-private.h` (the seam).

## Content

- `gtk_test_accessible_assert_role`, `_property`, `_state` for the bin and its child.
- GTK 4.24 has no custom accessible actions, so the actions reach assistive technology through
  the menu, and a commit is announced with `gtk_accessible_announce`. `GtkTestATContext` does
  not record announcements: route them through one internal `priel_announce ()` whose test hook
  records message and priority, and assert on that.
- The keyboard and pointer path: each action of the bin is reachable from the row's menu in demo
  scene 2 — assert that the action names of the bin appear in the menu model shown on Shift+F10.
- RTL: `gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL)` inside the test; start and end swap.
- Large text: `gtk-xft-dpi` doubled inside the test; the icon's bounds lie inside the row's.
- Reduced motion and animations off: the two columns of the motion table, asserted on the bin
  with the settings switched in-process.

## Gate

```bash
./dev/gates.sh a11y
./dev/variants.sh all -- ./dev/gates.sh a11y        # light, dark, high contrast, high-contrast dark
meson test -C build --suite a11y --list | grep -c swipe-bin    # ≥ 6 cases
```

A follow-up for werkstatt's upstream log goes into the report: candidate G3 (custom accessible
actions) with what this widget had to do instead.
