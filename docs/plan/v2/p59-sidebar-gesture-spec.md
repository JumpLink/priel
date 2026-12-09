# P59 — `PrielSidebarGesture`: look and motion, specified

Status: resumed 2026-12-09 by [the remaining-work plan](../README.md); the spec names the app of the suite that hosts the gesture
Executor: `paid-opus` + Fable · Needs: P50 signed off · Unblocks: P60

**Goal.** `docs/design/sidebar-gesture.md`, complete enough that P60 chooses nothing — a swipe that
opens and closes an `AdwOverlaySplitView`'s sidebar, the one thing deprecated `AdwFlap` had and its
replacement does not. The sidebar stays libadwaita's; the gesture is the only addition. VibeOS
Files wrote an edge-swipe drawer with a docked form instead
(`files/src/fm-drawer.c:244`, `fm_drawer_attach_edge`).

**Read first:** `docs/design/adwaita-vocabulary.md`; `docs/design/touch-arbitration.md` (P50 — the
edge strip, the VibeOS compositor's 30 px, and the rank against `AdwNavigationView` and
`PrielSwipeBin` are decided there, not here);
`docs/decisions/0001-back-swipe-vs-row-swipe.md` in full, especially rule 2 and "The system back
gesture (2026-11-26)"; concept §8.2 row 4 and the A7 row of werkstatt's upstream-candidates log.
Measure `AdwOverlaySplitView`'s 25 setters, `AdwSwipeTracker`, `AdwSwipeable` and the deprecated
`adw_flap_set_swipe_to_open`/`_close` (`adw-flap.h:121,127`) in the installed 1.10 before writing:
the candidate's claim is that no setter among the 25 is a gesture, and what `AdwFlap` did is the
reference behaviour to match or to better.

## Deliverables

`docs/design/sidebar-gesture.md` with a **state table**, a **motion table**, the CSS nodes, the
API, the accessibility section and a **Retirement** section;
`tests/reftests/sidebar-gesture/<state>.ref.ui` (+ `.css`) for every row of the state table, built
from stock widgets only and rendered with `build/tests/render`. State names are the first column,
in backticks; no other table row in the file starts that way.

## Must decide

1. **What the thing is.** The sidebar is `AdwOverlaySplitView`'s and this block adds a gesture, so
   the natural shape is a gesture object an app attaches, not a wrapper widget that re-hosts the
   split view. Decide, and name what the rejected shape cannot reach — in particular whether a
   gesture object can move the sidebar at all through public API, or whether only
   `show-sidebar` can be set, which would make the drag a jump. If it is a jump, that is a no-go
   for the block: say so with the evidence and stop, and the finding goes to werkstatt's A7 row.
2. **Collapsed only.** `AdwOverlaySplitView` overlays its sidebar when collapsed and docks it
   when not. A gesture is meaningless on a docked sidebar. Say what the gesture does when the
   breakpoint changes mid-drag, and what it does while docked (nothing, asserted).
3. **Where the gesture starts.** Opening needs an edge; closing can start anywhere on the content
   or only on the sidebar. Give both, in sympathy with P50's edge rule: the strip width for stock
   GNOME and Phosh, and what happens on VibeOS where the compositor owns 30 px on either edge and
   cancels the app's sequence. One widget, two platforms, **detected at runtime, never by a build
   option** — name the runtime signal.
4. **The sidebar follows the finger 1:1** inside its width, and the dim layer over the content
   fades with the fraction. Give what the dim is (`AdwOverlaySplitView` already draws one when
   collapsed — cite its node and variable, do not invent a second) and whether this block touches
   it at all or only moves the sidebar.
5. **Motion table.** Follow 1:1. Opening past the commit distance, one pixel short, a flick that
   commits early, closing, a reversal, the breakpoint change mid-drag, a second touch on a running
   settle. Trigger, property, from, to, driver, clamp, reduced motion, animations off. The settle
   is the navigation spring with the release velocity, which is what the split view's own
   show/hide should already use — check and cite it, so a gesture-driven open and a
   button-driven open end identically.
6. **The commit distance.** The swipe row's max(72 px, 35 %) is the nearest precedent and the
   sidebar's own width is the natural extent. Pick one, with the reason, and say what the extent
   is when the sidebar is wider than the window.
7. **RTL.** The sidebar's edge mirrors. Say which edge opens it in each direction and how that
   interacts with the compositor's two-sided strip.
8. **Haptics.** Recommended: `armed` once per gesture at the commit distance, `commit` at an
   armed release, nothing on cancel — as the swipe row has it. Confirm or replace, consistent
   with `docs/design/touch-arbitration.md` point 8.
9. **Reduced motion and animations off**, per motion row. A finger still moves the sidebar.
10. **Pointer and touchpad.** Two-finger horizontal scrolling at the edge, and `allow-mouse-drag`
    as the v0 widgets have it. Say which of these can open the sidebar and which cannot, citing
    P50 point 6 rather than re-ruling it.
11. **Accessibility.** The sidebar already has a button and a key path through the app; this
    block adds no new action and must not remove one. Say what is announced when the gesture
    opens or closes it, if anything beyond what the split view already announces, and assert that
    nothing changes for a person with no touchscreen.
12. **Where it may appear.** A collapsed overlay sidebar whose content is navigation. Not a
    sidebar that holds an editor. The documentation says it.
13. **API**, final: the type, the properties (the equivalents of `swipe-to-open` and
    `swipe-to-close`, so an app moving off `AdwFlap` recognises them), and how an app attaches it.
14. **Retirement.** A7 is a libadwaita candidate, and the candidate is literally "give
    `AdwOverlaySplitView` what `AdwFlap` had". If libadwaita ships it: what Priel deletes, and
    whether an app's migration is deleting two lines of attachment. Shape the API so the property
    names are the ones libadwaita would choose, and say so — that is the cheapest possible
    retirement, and it is available here in a way it is not for the other blocks.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/sidebar-gesture.md
for s in $(grep -oP '^\| `\K[a-z0-9-]+(?=` \|)' docs/design/sidebar-gesture.md); do
  ./dev/headless-run -- build/tests/render tests/reftests/sidebar-gesture/$s.ref.ui /tmp/$s.png || exit 1; done
./dev/variants.sh all -- ./dev/headless-run -- build/tests/render tests/reftests/sidebar-gesture/half-open.ref.ui /tmp/sg-%s.png
grep -qE '^## Retirement' docs/design/sidebar-gesture.md
grep -c '^Signed off: ' docs/design/sidebar-gesture.md     # 1, by delegation (0008)
```

All fourteen points are answered with a value and a reason, and no value is missing from the
vocabulary file. Every claim about `AdwOverlaySplitView`'s public surface carries the header and
line it came from. If the sidebar cannot be moved a fraction at a time through public API, that is
a no-go: write it down with the evidence, say so and stop — P60 is skipped and the finding goes to
werkstatt's A7 row.
