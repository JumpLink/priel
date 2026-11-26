Status: go

# 0002 — Pull to refresh: stock GTK can carry it

Date: 2026-11-25 · Written by `paid-sonnet` (plan P19) · Affects P20, P21

## Question

Can a widget claim a downward pull at the top of a `GtkScrolledWindow` without breaking
scrolling, using public API only? Evidence: `demo/prototypes/refresh-spike.c --self-test`, run under
`dev/headless-run --size 360x740` on injected touch (60 Hz virtual monitor), against a 1,000-row
`GtkListView` and `GtkListBox`.

## Approach

A touch-only `GtkGestureDrag` in the **capture** phase on a wrapper around the scrolled window. At
`drag-begin` it reads the vertical adjustment: armed only if the value is at its lower bound. A
downward first movement past the claim threshold sets the sequence `CLAIMED`; anything else sets it
`DENIED`, so scrolling is untouched. Thresholds, axis dominance and direction come from
`EbbSwipeTracker`'s seam. The content follows 1:1 through the scrolled window's `margin-top`.

## Finding that changes the P20 spec

**The claim threshold must be at or below GTK's own drag threshold (8 px), not the 16 px of
`AdwSwipeTracker`.** With 16 or 12 px the pull was never claimed: `GtkScrolledWindow`'s own drag
claims the sequence at about 10 px of movement, which denies the wrapper's gesture before it
decides (instrumented: the wrapper's gesture received updates to about 10 px, then stopped). At 8 px
and at 4 px every pull was claimed. The spike runs at 8 px. P20 must take the value from
`GtkSettings:gtk-dnd-drag-threshold` rather than a literal, and record that the refresh gesture
claims earlier than a back swipe.

## Observed

| Trace | Result |
|---|---|
| pull down at the top | claimed once, ended once; content followed to 116 px of a 120 px drag; the list did not scroll; margin back to 0 afterwards. Both hosts |
| drag down while scrolled 300 px | list scrolled (to 0 by the drag), no claim |
| drag up at the top | list scrolled (about 349 px), no claim |
| fling the list to the top, finger lifted | kinetic scrolling ended at 0, no claim, margin untouched |
| pull down 40 px, then up past the origin | **recorded: scrolling does not resume in the same touch.** The sequence stays claimed; the offset goes negative (down to -97) and the content stays put. Resuming is a UX question for P20 |
| horizontal drag on a nested horizontal scroller | inner scroller scrolled (about 495 px); no claim |
| pull down while GTK's overshoot glow would show | recorded with `/tmp`-saved screenshot: **both do not appear.** A claimed pull denies the scrolled window's own drag, `edge-overshot` is not emitted (0 times) and no glow is drawn. Only the moved content (120 px of empty space above row 0) is visible. A pull that is not claimed (drag too slow to arm, or started elsewhere) still gets GTK's glow |
| a 1,000-row fling after ten pulls | untouched: n=145 p50 16.67 p95 16.75 max 17.03 missed 0; after ten pulls: n=142 p50 16.67 p95 16.69 max 16.73 missed 0 (the P03 statistics) |

One harness remark that is not a platform finding: kinetic scrolling of an earlier trace keeps
moving the adjustment, so a test must wait for it to hold before the next trace.

## Public API the approach leans on

`GtkGestureDrag`, `gtk_gesture_single_set_touch_only`, `gtk_event_controller_set_propagation_phase`
(`GTK_PHASE_CAPTURE`), `gtk_gesture_set_state` (`CLAIMED`/`DENIED`), `GtkScrolledWindow`,
`gtk_scrolled_window_get_vadjustment`, `gtk_adjustment_get_value`/`get_lower`,
`gtk_widget_set_margin_top`, `GtkSettings:gtk-dnd-drag-threshold` (to be read in P20). No private
symbol, no patched GTK, no timing hack.

## Verdict

Go. Pull to refresh is feasible with stock GTK on both list hosts, does not disturb scrolling, a
fling, a nested horizontal scroller or frame times, and replaces the overshoot glow while a pull is
claimed. P20 starts, with two inputs from this file: the 8 px claim threshold and the
no-resume-in-the-same-touch behaviour.

## Upstream candidate

G1 (no overscroll API on `GtkScrolledWindow`) is confirmed as the reason this needs a wrapper and a
margin: a pull cannot move the content without leaving the scrolled window's own coordinate space,
and a competing claim must beat GTK's ~10 px. For werkstatt's upstream log; Pascal files it.

### What the widget did around `GtkScrolledWindow` (P21)

Recorded for werkstatt's G1 entry. `PrielRefreshView` ships and still has to work around the missing
overscroll API:

- A touch-only drag gesture in the capture phase on the wrapper, so it sees the touch before the
  scrolled window does. It claims only when the content is at its top, the drag is downward and at
  least as vertical as horizontal; anything else is denied and scrolls as stock GTK.
- It swallows the claim threshold (`gtk-dnd-drag-threshold`, read as an int at drag-begin): the pull
  starts at 0 when the claim happens, so the content does not jump by the threshold.
- It maps the pull to a gap above the child (its own 1:1-then-rubber-band curve) rather than using
  a scroll offset, because the adjustment cannot go below its lower bound.
- The scene probe subtracts the gap from the scroll value when it reports where the content is.

