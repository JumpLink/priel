# P05 — Conformance with `AdwSwipeTracker`

Status: done 2026-11-25
Executor: `paid-sonnet` · Needs: P04 · Unblocks: P13

**Goal.** Settle concept §4.4's one real tension with a test: does a swipe on Ebb's tracker
behave like a stock Adwaita swipe?

## What "the same" means

The two trackers do not answer the same question out of the box: `AdwSwipeTracker` snaps to the
nearest of its snap points, Priel arms at `MAX (72 px, 35 %)`. So the comparison is defined, not
assumed. Drive a real `AdwSwipeTracker` on an `AdwSwipeable` test widget with snap points 0 and 1
and **`distance = 2 × arm distance`**, which puts its midpoint exactly on Priel's arm distance.
Then compare, per trace of the corpus:

| Quantity | Must agree |
|---|---|
| whether a swipe begins, and at which event | exactly |
| offset per update | within 0.5 px |
| release velocity | within 2 % |
| outcome (`end-swipe`'s `to` of 1 against `commit`) | exactly |

## Files

`tests/conformance-tracker.c` (suite `display`), `tests/adw-swipeable-fixture.{c,h}`,
`docs/results/conformance.md` (the table per trace, the mapping above, every disagreement).

## Gate

```bash
./dev/gates.sh display
```

All four rows hold on every trace, at widths 100, 360 and 400, for touch and — if P03 could
inject it — for touchpad scrolling.

**Stop and report** on any disagreement that is not a bug in Ebb. The fallback is decided:
Priel uses `AdwSwipeTracker` directly, because the Adwaita rule outranks sharing — but Pascal
makes that call, with the disagreeing traces in front of him. Either way the finding is evidence
for upstream candidate G2; list it as a follow-up for werkstatt in the report.
