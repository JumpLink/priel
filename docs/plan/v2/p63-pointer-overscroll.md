# P63 — `EbbOverscroll` and the refresh view's pointer path

Status: done 2026-11-28
Executor: `paid-sonnet` · Needs: P50, P21 · Unblocks: P65

**Goal.** A pull to refresh that a wheel, a touchpad and a docked phone can reach. VibeOS Browser
arms its refresh from a touch and nothing else (`browser/src/nb-refresh.c`), so a phone in a dock
with a mouse, and every desktop running the same app, has no refresh gesture at all.
`PrielRefreshView` has the same gap: P21 built the touch path.

**No spec phase.** The look is already decided — this is `PrielRefreshView`'s existing gap,
spinner and motion table, reached by a second input. Nothing new is drawn and no new value is
chosen. That is v0 rule 1's single-S-phase case. If the work turns up a *visual* question (a
pointer-only affordance, a different arm indication for the wheel), that is a finding to report,
not a thing to design here.

**Read first:** `docs/design/refresh-view.md` — the whole file, and especially the arm distance,
the gap, the motion table and the capture-phase claim at the lower bound of the adjustment;
`docs/design/touch-arbitration.md` (P50 point 6 — which pointer and wheel inputs may arm a
refresh is decided there, not here); `src/priel-refresh-view.c` and
`src/priel-refresh-view-private.h` (the existing seam and the `allow-mouse-drag` property P22
added); `behaviour/ebb-swipe-tracker.c` (how an Ebb helper already turns input into a fraction);
concept §8.2 row 8.

## Files

`behaviour/ebb-overscroll.{c,h}` (accumulate scroll deltas at a boundary into a fraction, with the
decay and the reset rule), `behaviour/tests/overscroll.c`, `src/priel-refresh-view.c` (the pointer
path only), `tests/refresh-view-pointer.c`, `demo/prototypes/overscroll-demo.c` (MIT,
`-Dexamples=true`, not installed, with a `--self-test`).

**The touch path is not yours.** P21 built it and P23 may still file defects against it. This
phase adds a second way in and changes no line that a touch sequence reaches. A change that the
touch path can see is a stop-and-report.

**Not in this phase:** `demo/` proper and `docs/design/demo.md`. Preset 14 lands in P65.

## What it does

1. **A scroll at the boundary accumulates.** When the adjustment is at its lower bound and more
   scroll-up arrives, the deltas accumulate into the same fraction the touch drag produces, so the
   gap, the spinner and the arm threshold are the existing ones, unchanged.
2. **It decays and resets.** A wheel has no release, so the helper needs both: a pause ends the
   gesture (the kinetic scroll's own end is the first candidate — use `GDK_SCROLL_END` where the
   device sends it), and a fraction below the arm distance returns. Give the rule from what GTK's
   own kinetic scrolling does; invent no timeout that the toolkit does not already have.
3. **A discrete wheel and a smooth touchpad are not the same.** A notched wheel sends large
   discrete deltas and no end event; a touchpad sends a smooth stream with a proper begin and end.
   Both must reach the arm distance in a motion that feels deliberate rather than accidental. Say
   what each needs and test both.
4. **A primary-button drag** behaves as `allow-mouse-drag` already specifies for the v0 widgets.
   This phase does not change that property's meaning, it only makes sure the refresh view honours
   it on the pointer path too.
5. **Nothing arms by accident.** The case to get right is a person scrolling a list up to its top
   and stopping there: that must not refresh. Whatever rule prevents it is the one `P50` point 6
   ranked — implement it, test it, and report if the spec left it open.

## Fixed by rule

- No visual change. The gap, the spinner, the arm distance and every duration stay exactly as
  `docs/design/refresh-view.md` has them: this phase proves that by running P21's existing visual
  and motion tests unchanged.
- No new value in `behaviour/` either — the decay and the reset come from GTK's kinetic scrolling
  constants or from the vocabulary file, cited in a comment.
- No `Ebb*` type in public API. Anything an app must set is an existing `PrielRefreshView`
  property or a new Priel-named one.
- No haptic. A pointer has none, and a touchpad is not the hand this block serves.

## Gate

```bash
./dev/gates.sh core display a11y visual
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run -- meson test -C build --suite behaviour   # every test of behaviour/
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-overscroll-demo --self-test
./dev/headless-run -- meson test -C build 'mouse drag'   # P22's drag, the demo's mouse scroll left with P33
git diff --stat src/priel-refresh-view.c       # the touch path is untouched: review it line by line
! grep -rn 'Ebb' src/priel-refresh-view.h
./dev/check-symbols.sh && ./dev/girs-check.sh
```

- **unchanged:** every P21 visual test, every P21 motion test and every P21 touch display test
  passes with no reference and no expectation edited. An edited reference is a regression, not a
  rebaseline.
- **behaviour tests:** accumulation reaches the fraction; the decay returns it; a discrete wheel
  and a smooth stream each arm with the deltas the spec of this phase names; `GDK_SCROLL_END` ends
  the gesture where the device sends it and the fallback ends it where it does not.
- **display:** a wheel at the top arms and refreshes; a wheel that stops short returns; scrolling
  a long list up to its top and stopping does **not** refresh; a middle-drag and a primary-button
  drag behave as P50 point 6 ruled; a touchpad two-finger scroll arms.
- **arbitration:** the rows of `docs/design/touch-arbitration.md`'s vector table that name
  `EbbOverscroll`, as display tests.
- **a11y:** the refresh action's existing key and menu path is unchanged — this block adds an
  input, never a requirement.

Append to the report, for werkstatt's upstream log: what GTK would need for a scrolled window to
offer an overscroll fraction at a boundary, since this is the second widget in Priel to want one.
