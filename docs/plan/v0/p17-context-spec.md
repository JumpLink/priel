# P17 — Context menu: `GtkPopoverBin` audit and spec

Status: done 2026-11-25 (signed off provisionally by delegation)
Executor: `paid-opus` + Fable · Needs: P03 (touch injection, for the long press) · Unblocks: P18

**Goal.** Decide what v0 block 5 is. The concept planned `PrielContextBin` because Fractal, Paper
Plane and Curlew each wired a context menu by hand. Since then **GTK 4.22 ships `GtkPopoverBin`**:
a child, a `menu-model`, a secondary click, a touch-only long press and the menu shortcut.
Priel's rule is never to build beside a sufficient public API — so first measure, then specify
only the gap.

**Read first:** `docs/design/adwaita-vocabulary.md` (context menus, rows); GTK's
`gtk/gtkpopoverbin.c`; libadwaita's `adw-sidebar.c` and `adw-tab-box.c` for how its own context
menus are built; concept §8.1 "Context menu holder".

## Deliverables

- `tests/popover-bin-audit.c` (suite `display`): one test per requirement below against a stock
  `GtkPopoverBin`. A requirement GTK does not meet is an *expected failure* with a comment — the
  suite turns red the day GTK closes the gap.
- `docs/design/context-bin.md`: the audit table (requirement, measured behaviour, gap or not),
  the recommendation, and for outcome B the state table, motion table, CSS nodes, API and
  accessibility section, with references in `tests/reftests/context-bin/`.

## Requirements to measure

1. The same menu from a secondary click, a touch long press, the Menu key and Shift+F10.
2. Movement beyond the drag threshold cancels the press: scrolling never opens a menu.
3. The release after a long press does not activate the row.
4. Adwaita's context menu: no arrow, start-aligned, at the press point. The popover that
   `GtkPopoverBin` builds from a model keeps its arrow and is not start-aligned.
5. From the keyboard the menu sits at the bottom start corner, mirrored in RTL.
6. The **row** shows `.has-open-popup` while the menu is open; `GtkPopoverBin` puts the class on
   its child, where the stylesheet's `row.activatable.has-open-popup` does not see it.
7. Inside a `GtkListBoxRow` the row's 2 px padding leaves an edge that does not open the menu
   (libadwaita's sidebar removes the padding for exactly this reason).
8. A `setup-menu` moment before the menu maps.
9. One `long-press` haptic when a touch opens the menu.
10. Alt+Left and the Back key close the menu and are not swallowed.
11. The accessible `has-popup` property, and what a screen reader hears.

## Must decide

- **Outcome A — GTK's widget is enough.** Block 5 ships as documentation and a demo scene: the
  host pattern for a row, a configured popover, and Curlew uses `GtkPopoverBin` directly.
- **Outcome B — a thin `PrielContextBin`** that wraps `GtkPopoverBin` or composes the same stock
  pieces and adds only the measured gaps. Never a re-implementation.
- Either way: the pressed appearance is the row's own `:active` while the finger is down and
  `.has-open-popup` while the menu is open, on the stylesheet's 200 ms row transition. Nothing
  announces "a menu is coming" — say so explicitly, so P18 does not invent it. The long press
  uses the system's `gtk-long-press-time` unscaled (libadwaita doubles it only where the item
  can also be dragged). Reduced motion and high contrast change nothing beyond the popover's
  own behaviour — confirm by screenshot.

## Gate

```bash
./dev/gates.sh display                                   # the audit runs; expected failures are listed
! grep -inE 'tbd|todo|open question' docs/design/context-bin.md
grep -cE '^Outcome: [AB]$' docs/design/context-bin.md    # 1, chosen by Pascal
grep -c '^Signed off: ' docs/design/context-bin.md       # 1
```

In the report, as follow-ups for werkstatt: each gap of `GtkPopoverBin` as a GTK upstream
candidate, and a note that the concept's block 5 predates this widget.
