# P32 — `PrielScrollView`: look and motion, specified

Status: running since 2026-11-27 (decision 0007: go)
Executor: `paid-opus` + Fable · Needs: decision 0007 with `Status: go` · Unblocks: P33 · Does not block P23

**Goal.** `docs/design/scroll-view.md`, complete enough that P33 chooses nothing. A scroll view
for any `GtkScrollable` child, with `GtkListView` first, since Curlew's lists are the consumer.

**Read first:** `docs/design/adwaita-vocabulary.md`; `docs/research/vibeos-smoothness.md`
(sections 1, 2, 4, 5 and 6 option a); `docs/decisions/0007-scroll-view-go-no-go.md` (the gap that
justified this phase); `docs/design/refresh-view.md` (the scroll view meets the refresh view and
the swipe bin in one list, so the three must not fight for a touch).

## Deliverables

The spec with state table, motion table, CSS nodes, API, accessibility section and
documentation paragraph; `tests/reftests/scroll-view/<state>.ref.ui`; the parity vectors for the
physics as a table in the spec, from AOSP's `OverScroller` with Spongy as test oracle.

## Must decide

1. **Wrap or replace.** Wrap `GtkScrolledWindow` wherever a public API is sufficient. Name each
   behaviour the wrapper cannot reach (kinetic curve, velocity estimator, content displacement
   past the end) and the narrowest public mechanism for it. A re-implementation of any part is a
   finding with the reason, not a default.
2. **The child.** Any `GtkScrollable`, so a `GtkListView`, `GtkColumnView`, `GtkTextView` and a
   viewport all work. Say what a non-scrollable child does and what `hscroll`/`vscroll`
   policies, `propagate-natural-*`, focus scrolling, keyboard and mouse wheel keep doing.
3. **Fling.** Android's spline from AOSP `OverScroller` (friction, inflexion and the 100-sample
   spline), written from the AOSP source, with Spongy as a reading aid only. Minimum and maximum
   fling velocity, density-scaled. A `deceleration` tuning is allowed only if it is a parameter of
   `behaviour/`, not a new public constant.
4. **Velocity.** Least squares over 100 ms with the stopped rule (`EBB_VELOCITY_LSQ`). Say how
   this interacts with the Adwaita preset for the swipe tracker, which keeps the mean.
5. **Accumulation.** Android's flywheel (`OverScroller.java:425-431`), capped by the maximum fling.
   Changed 2026-11-27 from GTK's rule (`gtkscrolledwindow.c:3414-3433`), which settles under equal
   flicks: Pascal wants to wind a fling up. The spec's "Accumulation" section is the authority.
6. **End of the content.** iOS rubber band through `ebb_rubber_band`, `c = 0.55`, `d` the view
   dimension, with the content **displaced**, one translation. No stretch, no scale. Spring back
   by `AdwSpringAnimation` with the navigation spring, clamp decided and reasoned. The stock
   overshoot node is drawn only while the displacement is 0.
7. **Slop and press feedback.** Whether the content stays the slop behind the finger or jumps
   (the research note recommends no jump and no lag); the 100 ms `:active` delay while scrolling.
8. **Meeting the others.** Which of the scroll view, `PrielRefreshView` and `PrielSwipeBin` claims
   which touch at the top of a list and at the end, with the rule written once, and where the
   refresh view's gap and the scroll view's displacement coexist.
9. **Adwaita look.** No new motion constant, radius, opacity or colour. Overlay scrollbars as
   stock. Reduced motion and animations off per motion row.
10. **Accessibility.** Role, scroll actions through the accessible API, a keyboard and wheel path
    that is unchanged, reduced motion honoured.

11. **Device criterion (0007).** On `flick.trace` the distance travelled 500 ms, 1 s and 2 s
    after release must be at least AOSP `OverScroller`'s for the same release velocity, with stock
    GTK as the lower reference. Pascal's words: he wants to wind up a fling, and the list should
    keep going after he lets go. State the vectors, and write the check for `bench/analyse.py`.

A gap that only a new vocabulary value could fill is a finding to write down, as P20 did.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/scroll-view.md
ls tests/reftests/scroll-view/*.ref.ui | wc -l          # one per row of the state table
grep -c '^Signed off: ' docs/design/scroll-view.md      # 1, written by Pascal
```
