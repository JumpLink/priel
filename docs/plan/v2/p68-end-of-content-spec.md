# P68 — One end of content: the refresh pull and the spring, specified

Status: done 2026-11-28, signed by delegation (0008); no Fable revision, it decides motion, not a look
Executor: `paid-opus` writes the draft, `paid-opus` + Fable revises it · Needs: P32, P50 ·
Unblocks: P69

**Goal.** `docs/design/end-of-content.md`: one rule for what a list does when a finger, a fling or
a touchpad reaches its end, at the top and at the bottom, with and without a refresh view. Pascal
on the 6T, 2026-11-28: the refresh pull and the spring at the end behave too differently; Priel
should set one best practice and not allow very different behaviour
(`docs/results/2026-11-28-device-notes.md`).

**Why now.** Today one list has two ends that share nothing:

| | Top, in a `PrielRefreshView` | Bottom, or top without one |
|---|---|---|
| Under the finger | 1:1 up to 72 px, then nearly a wall (`refresh-view.md:44`, multiplier 0.1) | iOS band from the first pixel, 0.55 (`scroll-view.md:67`) |
| Return | the navigation spring, to 0 or to the 48 px gap (`refresh-view.md:266`) | the same spring, to 0 (`scroll-view.md:282-284`) |
| A fling arriving | a bounce that never arms (`scroll-view.md:479`) | the same bounce |

The return is already one spring. The curve under the finger is not, and today the wall at 72 px
is also the only thing a finger feels when the refresh arms.

**Evidence to read, not values to copy.** iOS: `UIRefreshControl` is a reading of the scroll
view's own rubber band, so both ends resist alike and the content holds at the spinner while it
refreshes. Material: `SwipeRefreshLayout` moves the indicator at half the finger's speed
(`DRAG_RATE` 0.5) and arms at 64 dp of indicator travel, so about 128 dp of finger; Android 12's
stretch overscroll is the same at both ends, and the refresh takes the top end's place. Adwaita
has neither. Give each source with a link or a `file:line`.

## Must decide — at most five decisions, signed by delegation (0008)

1. **One curve.** Whether the pull at the top of a refresh view follows the scroll view's band, and
   so whether a person feels any difference between the two ends before the refresh arms. Say what
   a refresh view over a stock `GtkScrolledWindow` does then.
2. **The arm distance.** Measured on the finger or on the content, one number, from the evidence
   above. It replaces 72 px only if the band makes 72 px of finger too short or too long.
3. **How arming is felt.** With a band there is no wall at the arm distance. What tells the
   person the refresh is armed: the icon at full strength and the `armed` haptic, which exist, or
   something more, without a new colour or shape.
4. **Pointers.** A touchpad's two-finger scroll at either end: the band, or nothing. The wheel.
   Consistent with P50 point 6 and with P63, which is built.
5. **What an app may change.** Today no public property sets the coefficient, the arm distance or
   the spring. Confirm that none will, and list what stays an app's choice (whether to refresh at
   all, `allow-mouse-drag`).

Plus, without a decision: a table of every end in Priel — list top and bottom, the pager's first
and last page (P50 decision 16: no overshoot), a row's swipe past its last action, the sidebar
strip — and what each does, so the rule reads as one concept.

## Deliverables

- `docs/design/end-of-content.md`, **at most 300 lines**, a motion table in the form of
  `scroll-view.md`'s, a `## Findings` and a `## Decisions for sign-off` with at most five entries.
- The amendments it needs in `refresh-view.md` and `scroll-view.md`, as a list in the spec, not
  edited in those files: they are signed, and they change when this one is signed.
- No reference render unless the look changes. The holding gap and the spinner are signed.

## Authorities

`docs/design/touch-arbitration.md` (signed): point 4 and decision 4 (the pinned header travels
with the gap and the displacement), point 6 (which inputs may arm), "Both at once" (`:473`). Where
this brief contradicts a signed decision, follow the decision and report it.

## Gate

```bash
f=docs/design/end-of-content.md
! grep -inE 'tbd|todo|open question' $f
[ "$(wc -l < $f)" -le 300 ]
[ "$(sed -n '/^## Decisions for sign-off/,/^Signed off/p' $f | grep -cE '^[0-9]+\. ')" -le 5 ]
[ "$(grep -c '^Signed off:' $f)" -eq 1 ]
uvx reuse lint
```
