# P60 — The sidebar gesture in Messages, and the row's second strip

Status: rewritten 2026-12-10 after P59 (`be5783e`): libadwaita's own gesture is the block, no Priel type is built
Executor: `paid-sonnet` · Needs: P59 signed · Unblocks: G1 (P66)

**Goal.** Block A7, in the shape [`docs/design/sidebar-gesture.md`](../../design/sidebar-gesture.md)
chose. `AdwOverlaySplitView` has had the swipe since libadwaita 1.4 (`enable-show-gesture`,
`enable-hide-gesture`). Priel adds no widget for it. What Priel owes is that its own row swipe does
not take the sidebar's edge away from it, plus a host app in the suite, plus the tests that hold
both.

**Read first:** `docs/design/sidebar-gesture.md` in full. The parts you build from are "Host app",
"Who takes the touch" (especially "The second strip, exactly"), "Motion", "Accessibility" and
"Follow-ups for other phases". The spec is complete by its gate, so anything you would have to
choose is a gap: stop and report. Also read `docs/design/swipe-bin.md` ("Against the back swipe",
"Hosting a bin in a row"), `docs/design/touch-arbitration.md` (point 5, rows C1, C2, C8, C11–C14,
decision 15) and `docs/design/demo.md`.

## Files

- `src/priel-swipe-bin.c`: the second strip, next to `in_back_strip`, exactly as the spec words it.
  Use public libadwaita 1.4 API only: `adw_swipeable_get_swipe_area` with `is_drag` TRUE,
  `adw_swipeable_get_progress`, and the split view's getters.
- `docs/design/swipe-bin.md`: one sentence in "Against the back swipe".
- `docs/design/touch-arbitration.md`: the two waiting cells from the spec's "Pointer, wheel and
  touchpad", and decision 15's answer.
- `demo/apps/demo-messages.c` (and `.h` if needed): the tree, the three rows, the breakpoint, the
  toggle and the filter, as the spec's host table gives them.
- `docs/design/demo.md`: the spec's paragraph on Messages.
- `po/`: "Toggle Sidebar" and "Inbox", with `de.po` complete in the same commit.
- `tests/sidebar-gesture.c` (`display`), `tests/swipe-bin-second-strip.c` (unit or `display`, as fits
  the existing swipe-bin tests), and the a11y test. The self-test gets cases for the sidebar.

**Not in this phase:** a `PrielSidebarGesture` type, a private seam, an `EbbSwipeTracker`, a
prototype program, and any change to the split view's own motion. P59 retired all of these.

## Fixed by rule

- **Public API only.** The sidebar and its motion belong to `AdwOverlaySplitView`, and this phase
  never reaches into them. A behaviour that needs a private symbol is a stop-and-report, and the
  finding goes into the report for werkstatt's A7 row.
- No colour, opacity, radius or pixel literal in C. The 32 px strip is read from the split view,
  never written down.
- Platform differences are not detected: on VibeOS the compositor's `wl_touch.cancel` does the
  work (spec, "Who takes the touch").
- No haptics (spec decision 6).

## Gate

```bash
./dev/gates.sh
./dev/headless-run --size 360x740 -- build/demo/priel-demo --self-test
```

- **second strip:** a unit test in LTR, in RTL and with `sidebar-position` at the end, on a root
  page. The cases: a touch inside the swipe area does not open the row's start side (or end side,
  for `GTK_PACK_END`). The same touch outside the area does open it. A docked split view, an
  open sidebar and `enable-show-gesture` FALSE each leave the row as before. A scroll is never
  inside the strip. Each case fails on `main` without the check.
- **display:** `tests/sidebar-gesture.c` replays V26 to V30 and the measured rows of the motion
  table against the Messages tree. It reads `adw_swipeable_get_progress` and `show-sidebar`. An edge
  drag opens and the page stays. A drag from beyond the strip pops the page. A drag on the dimmed
  content closes at the release and activates nothing.
- **visual:** the four references in `tests/reftests/sidebar-gesture/` compared against the stock
  split view in every variant. `half-open` gets the tolerance of one level that spec decision 11
  names, and no other reference does.
- **a11y:** the toggle button has its name and its state. F9 toggles. A pointer drag and a
  two-finger scroll leave the sidebar where it is. The suite passes with no touchscreen.
- The existing swipe-bin and arbitration tests stay green.

Append the ai-log row. For werkstatt's upstream log, the report gives A7's measurement line
(spec, "Follow-ups") and every public API the second strip leans on.
