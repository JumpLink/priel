# P62 — `EbbTextGuard`, the touch selection guard

Status: done 2026-11-27
Executor: `paid-sonnet` · Needs: P50 · Unblocks: P65

**Goal.** Selectable text inside a scrolling list stops eating the scroll. A touch that begins on
a `GtkLabel` with `selectable` set starts a text selection on the first millimetre of movement, so
a thread of selectable message bubbles cannot be scrolled with a finger that happens to land on a
word. VibeOS Messaging hit this (`messaging/src/msg-bubble.h`), the browser hit it in page text,
and Curlew has `bubble-select.ts` for the same reason.

**No spec phase.** This makes no visual decision: nothing is drawn, no value is chosen, no string
appears. It is one rule about who gets a touch, and P50 writes that rule. That is v0 rule 1's
single-S-phase case.

**Read first:** `docs/design/touch-arbitration.md` (P50 — the ranking of a text selection against
scrolling, and what the loser's path is); concept §8.2 row 7; `behaviour/ebb.h`;
`behaviour/ebb-swipe-tracker-private.h` (how an existing Ebb helper claims and gives up a
sequence). Measure `GtkLabel`'s `selectable`, `GtkText`, `GtkTextView`'s touch handling and
`gtk_label_set_extra_menu` in the installed GTK 4.24.1 before writing: whether the guard can defer
the selection or only prevent it depends on what those expose.

## Files

`behaviour/ebb-text-guard.{c,h}`, `behaviour/tests/text-guard.c`,
`demo/prototypes/text-guard-demo.c` (MIT, `-Dexamples=true`, not installed, with a `--self-test`)
hosting a scrolling thread of selectable bubbles.

Nothing in `src/`. Internal `ebb_` helper, no public API, no `Ebb*` in a public header.

**Not in this phase:** `demo/` proper and `docs/design/demo.md`. Preset 13 lands in P65.

## What it does

1. **A touch on selectable text does not select.** The sequence goes to the scrolling ancestor
   unless and until something says otherwise. This is the whole block.
2. **The something** is what P50 ranked: a long press, a double tap, or a menu item — whichever
   `docs/design/touch-arbitration.md` chose. Implement exactly that; choosing it here is out of
   scope, and a spec that left it open is a gap to report.
3. **A pointer is untouched.** A mouse drag over selectable text selects it, as it always did. The
   guard applies to touch sequences only, and a test asserts the pointer path is unchanged.
4. **A keyboard is untouched.** Shift+arrow selection, Ctrl+A and Ctrl+C keep working — those are
   the accessible path that makes the guard acceptable at all.
5. **It reverts cleanly.** Detaching the guard leaves the label exactly as it was, including any
   selection in progress.

## Fixed by rule

- Public GTK API only. Reaching into `GtkLabel`'s internals is a stop-and-report; so is any
  mechanism that depends on event ordering GTK does not document.
- No visuals, no string, no CSS, no haptic. `behaviour/` is MIT and carries none of those.
- If GTK cannot defer a touch selection through public API, the honest outcome is a guard that
  **prevents** it and offers the chosen second path — write that down with the evidence rather
  than simulating a selection by hand. A hand-rolled text selection is not in scope and never will
  be.

## Gate

```bash
./dev/gates.sh core
./dev/headless-run -- meson test -C build --suite behaviour   # every test of behaviour/
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-text-guard-demo --self-test
d=$(mktemp -d) && meson install -C build --destdir "$d" --quiet && ! grep -rn 'Ebb' "$d" --include='*.h'   # installed headers only
./dev/check-symbols.sh
```

- **behaviour tests:** a touch drag that starts on selectable text scrolls the ancestor and
  selects nothing; the chosen second path still selects; a pointer drag selects as before; the
  keyboard path is unchanged; detaching restores the original behaviour.
- **arbitration:** the rows of `docs/design/touch-arbitration.md`'s vector table that name
  `EbbTextGuard`, as tests — above all selectable text on a `PrielSwipeBin` row, where a
  horizontal drag belongs to the row and a vertical one to the scroller, and selectable text under
  a `PrielContextBin`, where the long press may already be taken.
- **the honest-outcome clause:** if the guard prevents rather than defers, the report says so in
  one sentence with the GTK evidence, and the demo prototype shows the second path working.

Append to the report, for werkstatt's upstream log: what GTK would need for a touch on selectable
text to behave this way without a guard, since every toolkit on a touchscreen wants it.
