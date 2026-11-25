# 0001 — Back swipe versus row swipe

Status: open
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

## Decision

## API consequence

Written after the decision, so that P13 can cite it: which properties `PrielSwipeBin` gets (two
action properties or one; automatic or explicit).
