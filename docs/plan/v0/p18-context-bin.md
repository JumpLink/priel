# P18 — Context menu, built

Status: done 2026-11-26
Executor: `paid-sonnet` · Needs: P06, P09, P11, P17 · Unblocks: P22

**Goal.** v0 block 5 in the shape Pascal chose in `docs/design/context-bin.md` (`Outcome: A` or
`B`). Read that file first; it is the whole design.

## Outcome A — no new widget

- `demo/scenes/` scene 6 with a stock `GtkPopoverBin`, hosted in a row exactly as the spec's
  host pattern says.
- A gi-docgen page "Context menus" that shows the pattern, so the next app does not wire it by
  hand again.
- `tests/context-pattern.c`: the requirements the pattern must meet, as tests on the demo's row.

## Outcome B — `PrielContextBin`

- `src/priel-context-bin.{c,h}`, `tests/context-bin.c`, `tests/a11y-context-bin.c`,
  `tests/reftests/context-bin/<state>.ui`, scene 6.
- It wraps or composes GTK's pieces as the spec says. API as specified (`child`, `menu-model`,
  `setup-menu`, …), `GtkBuildable`, final type.
- The `long-press` haptic through P06.

## Gate, both outcomes

```bash
./dev/gates.sh core display a11y visual
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run --size 360x740 -- ./dev/screenshot.sh scene-6 /tmp/scene-6/
./dev/check-symbols.sh && ./dev/girs-check.sh
```

- Four invocation paths each open the same menu, asserted one by one.
- An injected scroll over the row opens no menu; the release after a long press activates nothing.
- The row carries `.has-open-popup` exactly while the menu is mapped.
- A model swapped in the setup moment is the one shown.
- Alt+Left closes the menu and then reaches the navigation view.
- RTL in-process: the keyboard anchor is mirrored.
- `tests/popover-bin-audit.c` still reports the same expected failures as in P17. One that now
  passes means GTK moved: stop and report, the spec is stale.

Back: the first Back press (Alt+Left or the Back key) closes only the menu; the second reaches the
navigation view. The display tests assert both presses, one process per case.
