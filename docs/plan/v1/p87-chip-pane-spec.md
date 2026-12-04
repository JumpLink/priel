# P87 — `PrielFilterChip` and `PrielAdaptivePane`: look and behaviour, specified

Status: done 2026-12-04 — specs `docs/design/filter-chip.md` and `docs/design/adaptive-pane.md`, signed per decision 0008
Executor: `paid-opus` + Fable (`anthropic/claude-fable-5-2`; check `kontingent`, line `7d-fable`)
Needs: nothing · Unblocks: P88

**Goal.** `docs/design/filter-chip.md` and `docs/design/adaptive-pane.md`, each with a state
table and, where something moves, a motion table per v0's shared rule 2. Both widgets are
upstream candidates (0006 question 2, now 0009 step M2), so each spec ends with one paragraph on
what libadwaita would have to accept.

**Inputs, not references to copy:** `@gjsify/adwaita-extended` on gjsify `main`,
`packages/framework/adwaita-extended/src/`: `filter-chip.ts`, `adaptive-pane.ts`,
`adaptive-container.ts` and `size-class.ts`, with their `.spec.ts` files and stories. Read them
from a fresh checkout of the public repo. Curlew's use of both (search `projects/curlew/app/src`)
shows what a host needs.

**Read first:** `docs/design/adwaita-vocabulary.md` (the authority for every value), decisions
0006 and 0009, and the GNOME HIG pages on buttons, toggle buttons and adaptive layouts.

## What the specs must settle

1. **The chip.** What it is in HIG terms: a toggle with an optional remove button, a pill. Its
   CSS nodes, the radius family it borrows (Adwaita's pill, no new one), the selected state from
   the accent colour role, the remove button's target size on touch, and keyboard: Space toggles,
   Delete or BackSpace removes when removable. A row of chips: wraps or scrolls, and who decides.
2. **The pane.** One content shown in three containers by size class: inline at wide, an
   `AdwBottomSheet` at compact, an `AdwDialog` where the TS widget uses one. Which breakpoints,
   taken from `AdwBreakpoint` and the size-class values (600 and 1024 sp), not new ones. What
   happens to focus and to an open sheet when the window crosses a breakpoint. The GTK measurement
   recorded in `adaptive-pane.ts`'s comment is checked again on the current GTK and recorded.
3. **Strings.** The chip's remove button needs an accessible name built from the chip's label;
   the spec gives the msgid. Everything else comes from the host.
4. **Accessibility,** to v0's standard: roles (`GTK_ACCESSIBLE_ROLE_TOGGLE_BUTTON` or why not),
   names, large text at 200 %, RTL, reduced motion for the sheet.

No API promise: no `PRIEL_AVAILABLE_IN_*`.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/filter-chip.md docs/design/adaptive-pane.md
grep -c '^Signed off: ' docs/design/filter-chip.md docs/design/adaptive-pane.md   # 1 each, decision 0008
```

A value that cannot be drawn from `docs/design/adwaita-vocabulary.md` is a finding to write down,
not an addition to make. An addition is allowed only as 0001 rule 2 and the vocabulary rule say,
with its Additions row and its V row.
