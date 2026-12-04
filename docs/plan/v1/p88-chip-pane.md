# P88 — The chip and the pane, built

Status: done 2026-12-04 — `PrielFilterChip` and `PrielAdaptivePane`, one `AdwDialog` for dialog and sheet
Executor: `paid-sonnet` · Needs: P87 · Unblocks: P97

**Goal.** `PrielFilterChip` and `PrielAdaptivePane` in `src/`, LGPL-2.1-or-later, in the GIR, each
with a demo page, and the German catalogue complete in the same commit.

**Read first:** `docs/design/filter-chip.md` and `docs/design/adaptive-pane.md`. They are complete
by their own gate; anything you would have to choose is a gap: stop and report.

## Files

- `src/priel-filter-chip.{c,h}`, `src/priel-adaptive-pane.{c,h}`, in `src/meson.build` and the
  GIR's sources.
- `tests/` — `core` for the size-class decisions (port `size-class.ts`'s and
  `adaptive-container.ts`'s Node vectors as C vectors, the way P02 ported `swipe-rules`),
  `display` for crossing a breakpoint with the sheet open, `a11y` for roles, names and 200 % text,
  `visual` reftests for every row of both state tables.
- `demo/` — a page per widget, turned on in the demo by default (the demo shows every feature).
- `po/priel.pot` regenerated, `po/de.po` complete.

## Gate

```bash
./dev/gates.sh
./dev/check-symbols.sh
./dev/headless-run --size 360x740 -- build/demo/priel-demo --self-test   # 0 CRITICAL, 0 warn
msgfmt --check --statistics po/de.po -o /dev/null
```

Plus a GJS smoke line: construct both types once through `gi://Priel?version=0`.

No visual decision here. The TS package is not touched in this phase; its widgets become thin
subclasses in P97, once a consumer can load `@girs/priel-0` (P26).
