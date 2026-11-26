# P20 — `PrielRefreshView`: look and motion, specified

Status: done 2026-11-25 (signed off provisionally by delegation)
Executor: `paid-opus` + Fable · Needs: P19 with `Status: go` · Unblocks: P21

**Goal.** `docs/design/refresh-view.md`, complete enough that P21 chooses nothing. The platform
has just been fought in P19; this file makes sure it does not get to dictate the look.

**Read first:** `docs/design/adwaita-vocabulary.md`; `docs/decisions/0002-…`;
`docs/design/swipe-bin.md` (the two widgets must speak one language for "armed"); concept §8.1
"Pull to refresh".

## Deliverables

The spec with state table, motion table, CSS nodes, API, accessibility section, and the widget's
documentation paragraph on where it may be used; `tests/reftests/refresh-view/<state>.ref.ui`.
State names are the first column, in backticks.

## Must decide — the measured input is given, the answer needs a reason

1. **The resistance needs a constant the vocabulary does not have.** The concept says the
   content moves down "with rubber-band resistance". libadwaita's only rubber band tops out at
   10 px, and GTK's overshoot moves nothing. Recommended, with no new constant: the content
   follows the finger 1:1 from 0 to the arm distance — as every Adwaita swipe does inside its
   range — and beyond it libadwaita's overshoot formula applies (`d = 0.1 × 72`), so a 200 px
   pull rests about 10 px past armed. Confirm or replace; a new tension value is not an option.
2. **Arm distance** 72 px of visible travel, deliberately the row's. **Holding gap** 48 px.
   Confirm both against the spacing steps.
3. **Spinner size and place.** `AdwSpinner` is 16 px by nature and takes 16 to 64 by request.
   A 24 px spinner with 12 px above and below fills the 48 px gap on the grid — confirm, or 16
   or 32 with a reason. Fixed at the holding position and uncovered by the content, or centred
   in the growing gap. Horizontally: centred in the view or in a clamped content column.
4. **A spinner cannot be paused or made determinate.** While the finger pulls, it already spins.
   Say why a dim spinning spinner does not read as "already loading", or which stock element
   says "pull further" instead.
5. **Opacity.** Grows with the pull up to `--dim-opacity`, full when armed, the same 200 ms step
   as the swipe row's icon. The variable must never become a literal in C: nest two widgets,
   the outer one's opacity set from the pull fraction, the inner one styled by a class the
   widget toggles. High contrast has the same 90 %-to-100 % problem as the swipe row; give the
   same answer.
6. **The gap has no colour of its own.** It shows whatever lies behind the view. Check it under
   a view, a boxed-list page and a sidebar, and with an `AdwToolbarView` top bar above it.
7. **Motion table.** Released before armed: navigation spring, release velocity, clamped.
   Released armed: spring to the holding gap; `refresh-requested` at release. `refreshing` set
   FALSE: the same spring closes the gap — and if that happens before the gap has opened, the
   opening finishes first (no extra constant). `refreshing` set TRUE by the app (Ctrl+R): does
   the gap open without a gesture, and only when the list is at its top? A second touch during
   each transition.
8. **Reduced motion** (what changes for the transitions no finger drives) and animations off.
9. **Haptics**, as the swipe row: `armed` once per gesture, `commit` at an armed release.
10. **Sizes.** Compact, medium and wide as `demo.md` defines them; large text at 200 %.
11. **Accessibility, with the strings.** Busy state on the child, the polite announcement at
    start (English msgid, priority); the app announces the result.
12. **Where it may appear.** Only where content has a remote source and "check now" means
    something, and never as the only path: the app binds the same action to Ctrl+R, F5 and a
    menu item. The API cannot enforce it, so the documentation says it.
13. **API**, final: `child`, `refreshing`, `enabled`, `refresh-requested`.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/refresh-view.md
for s in $(grep -oP '^\| `\K[a-z0-9-]+(?=` \|)' docs/design/refresh-view.md); do
  ./dev/headless-run -- build/tests/render tests/reftests/refresh-view/$s.ref.ui /tmp/$s.png || exit 1; done
grep -c '^Signed off: ' docs/design/refresh-view.md     # 1, written by Pascal
```

All thirteen points are answered with a value and a reason, and no value is missing from the
vocabulary file.
