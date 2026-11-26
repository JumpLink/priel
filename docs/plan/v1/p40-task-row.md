# P40 — Reminder's `TaskRow` on `Priel.SwipeBin`

Status: open — waits for P29 (decision 0006 decided 2026-11-25)
Executor: `paid-sonnet` · Needs: P29 · Unblocks: nothing in v1

**Goal.** Reminder's task list swipes on `PrielSwipeBin`, and the TypeScript `SwipeRow`'s
hand-written gesture code is gone. This is the proof the concept's §9 asked for and P29 restated:
the API fits an app it was not shaped around.

The code lands in two repositories that are **not** Priel — `gjsify/gjsify` (the TS package) and
`projects/reminder` — each under its own `AGENTS.md` and gates. Never one commit across a
submodule boundary: the package first, then Reminder picks up the published version.

**Read first:** [decision 0006](../../decisions/0006-adwaita-extended-migration.md);
`docs/design/swipe-bin.md` (the host pattern, the roles, the CSS nodes); `docs/decisions/0001-…`;
Reminder's `AGENTS.md` and the gjsify hub's.

## Steps

1. In `@gjsify/adwaita-extended`: `SwipeRow extends Priel.SwipeBin`, same export name, same TS
   signal names (`primary`, `secondary`, `activated`), `@girs/priel-0` a peer dependency as the
   other `@girs/*` are. What goes is `swipe-row.ts`'s `GestureDrag`, its `SETTLE_MS` 180 ms
   `Adw.TimedAnimation`, its hand-built popover and its three menu paths; what stays is
   `setActionLabels`, `setSizeClass` and `writable`, which are app-layer words.
2. `swipe-rules.ts` stays untouched as the readable specification, with a comment pointing at the
   C vectors P02 implements. `rowMinHeight` stays: it is the app's touch-target policy, not
   Priel's geometry.
3. `TaskRow extends SwipeRow` is unchanged as a line of code — assert that by *not* editing
   `task-row.ts` beyond what step 1 forces.
4. In Reminder: bump the package, run its gates, and take the screenshots its `AGENTS.md` asks a
   UI change for.
5. One row in `docs/results/ai-log.md`, and a note in the package README naming `SwipeRow` as
   Priel's now.

## Gate

```bash
# in gjsify/gjsify, per its AGENTS.md:
gjsify workspace @gjsify/adwaita-extended check && gjsify workspace @gjsify/adwaita-extended test
! grep -n 'GestureDrag\|TimedAnimation\|PopoverMenu' packages/framework/adwaita-extended/src/swipe-row.ts
# in projects/reminder, per its AGENTS.md:
gjsify foreach -A check && gjsify foreach -A lint
gjsify workspace reminder-cli build && gjsify workspace reminder-cli test
```

Plus Reminder's headless screenshots of the task list at rest, mid-swipe and armed, on the
`pr-screenshots` branch its `AGENTS.md` names.

**Stop and report** if the swipe bin's API cannot express a row whose two actions appear as hover
buttons under a pointer: that is `SwipeRow`'s pointer path today, and losing it is a regression,
not a simplification. A gap in `docs/design/swipe-bin.md` is a gap, not a choice.
