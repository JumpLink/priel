# 0001 — Back swipe versus row swipe

Status: provisional
Date: 2026-11-25 · Prototype: `demo/prototypes/arbitration.c` (P07) · Verdict by Pascal, P08

`AdwNavigationView` pops on a one-finger swipe towards the trailing side (right in LTR, left in
RTL). A row's leading action is the same movement. Only one of them can take it. The verdict
decides which properties `PrielSwipeBin` gets, so it comes from a thumb on the 6T, not from a
headless run.

## The rules

1. **Navigation outranks row actions.** On a page that can pop, the row does not claim the
   direction that pops. *Automatic*: the row finds its `AdwNavigationPage` and asks the
   navigation view. *Explicit*: the app builds the row without that action.
2. **Row inside, navigation from the edge.** The row claims inside its bounds, except in a 32 px
   strip along the leading edge, which navigation keeps.
3. **First mover.** Both trackers run; the row is the descendant, so it claims first at 16 px.

The prototype's header-bar menu switches the rule (1 automatic, 1 explicit, 2, 3) and the text
direction at runtime. How to start it: `dev/device.md`.

## Protocol

About 40 minutes. Ten minutes per rule, in both directions of text. In each: archive rows on the
root page, push, swipe rows on the pushed page, swipe back, reverse a swipe halfway.

## Notes per rule

### Rule 1, automatic

### Rule 1, explicit

### Rule 2

### Rule 3

## Questions

- Which rule is predictable after ten minutes? Which one produced a wrong action?
- Under rule 1: is "this row has one action fewer on a pushed page" confusing or invisible?
  Automatic or explicit?
- Does the answer hold in RTL?
- Is the decision per page or per row?
- Haptics: does each of the five events vibrate? Is `armed` distinct from `commit`? Swipe to
  armed and back: exactly one tick?

## Provisional by delegation (2026-11-25)

Pascal moved the thumb test from P08 to the device review in P16. It then runs on the real
widget, not on the prototype. Until then the rules are adopted provisionally, exactly as the P07
prototype implements them (`demo/prototypes/arbitration.c`):

- **Rule 1 in its automatic form is in force.** When the finger lands, the row looks for its
  `AdwNavigationPage`. If the page has `can-pop` and `adw_navigation_view_get_previous_page`
  returns a page, the row does not claim the direction that pops (`page_can_pop`,
  `probe_begin_cb`). The check runs per touch, so a row on a root page keeps both sides.
- **RTL.** The row's tracker is reversed, as `AdwNavigationView` reverses its own. The side that
  rule 1 takes away is the start side in both directions of text.
- **A reversal cancels.** The offset is clamped at the start of the gesture (`on_update`), and
  the release decides with `ebb_decide`. A swipe that comes back past its start never opens the
  other side and never commits the other action.
- **Haptics.** `armed` once per gesture at the first crossing, `commit` at a committing release,
  nothing on cancel, at P06's default strengths. Pascal tunes them by feel in P16.

Rules 2 and 3 and the explicit form of rule 1 stay in the prototype's menu so that P16 can compare
them. The questions above stay open until then.

## The system back gesture (2026-11-26)

VibeOS has its own back gesture in the compositor (`extension/back.js` in the VibeOS tree): a
touch that starts in a 30 px strip on either screen edge, above the gesture bar, and moves more
across than along past the touch slop. It then goes back the way the app shows it: it clicks a
visible Back button found through accessibility, presses Escape for a dialog, or sends Alt+Left.
A finger that rests on the edge for 250 ms without moving goes back to the app.

- **Who wins.** The compositor sees the touch before the app and recognizes the swipe at the slop,
  long before the row claims at 16 px. Once it recognizes, the app's sequence is cancelled, so
  the row springs back and `AdwNavigationView`'s own swipe cancels too. One back, never two. To
  confirm on the 6T in P16: a row swipe that starts in the strip.
- **What it means for the rules.** On VibeOS, rule 2 holds whatever Priel does: the edge belongs
  to the system, the inside to the row. Rule 1 still decides the inside of a pushed page, where
  `AdwNavigationView`'s swipe and the row's start side meet.
- **Android and iOS do the same.** Android's gesture navigation takes a swipe from either edge for
  back, and an app can only exclude a limited height per edge
  (`View.setSystemGestureExclusionRects`); row swipes in Gmail work inside, the edge goes back.
  iOS goes back from the leading edge only, and row swipe actions work everywhere else. Neither
  turns off row actions on a pushed page; both split by where the finger lands.
- **Consequence for P16.** Compare rule 1 automatic against rule 3 on VibeOS: with the system
  owning the edge, rule 1's lost start side may cost more than it protects. Stock GNOME and Phosh
  have no edge back gesture, so the answer must also hold there, where `AdwNavigationView` is the
  only back swipe.

## Decision

Rule 2: the row claims inside its bounds, and the back swipe keeps a 32 px strip along the
leading edge of the navigation view (decided 2026-11-30, see below).

## API consequence

`PrielSwipeBin` gets two action properties, `start-action` and `end-action`, and no property for
the arbitration. The bin applies rule 1 itself.

This API holds whatever P16 decides. Under the explicit form the app leaves `start-action` unset
on a pushed page and the bin loses its check. Rule 2 replaces the check by the 32 px strip, inside
the bin. Rule 3 removes the check. None of them adds or removes a property.

## Decision (2026-11-30)

Pascal's device verdict (6T): the P73 shell pushes every demo app onto the home page, so under
rule 1 a rightward swipe on a contact row dragged the whole page back instead of opening the
row's start action. That is wrong on the device. Rule 2 replaces rule 1, as on Android and iOS:
the row claims inside its bounds, and the back swipe keeps only a 32 px strip along the leading
edge, mirrored in RTL. The strip is measured against the `AdwNavigationView`, where its swipe
begins, and its width is `edge_strip_px` in the Adwaita preset. On a root page both sides stay
available everywhere.
