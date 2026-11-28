# P61 — `EbbLongPress`, the second action

Status: done 2026-11-27
Executor: `paid-sonnet` · Needs: P50, P06 · Unblocks: P65

**Goal.** A long press on a control fires that control's second action, with the timing, the
cancellation and the haptic every app otherwise rewrites. VibeOS Calculator puts the inverse
function behind a held button (`calculator/src/calc-button.h`), Clock clears the whole field when ⌫
is held (`clock/src/timer-setup.h`), Dialer dials the voicemail from a held `1` (`dialer/src/dialpad.c`),
Files opens the item menu (`files/src/fm-list.c`).

**No spec phase.** This makes no visual decision: it is timing, cancellation and one haptic, and
every value it uses already exists (`gtk-long-press-time`, the P06 events, the drag threshold).
That is v0 rule 1's single-S-phase case. Anything that *would* be a visual decision — a press-and-hold
progress indicator, a growing ripple, a shrinking button — is **not in this phase**: if the work
suggests one, report it as a P2 candidate and build none of it.

**Read first:** `docs/design/touch-arbitration.md` (P50 point 3 — the long press has three
claimants and the ranking is decided there, not here); `docs/design/context-bin.md` (how Priel
already handles a long press: `gtk-long-press-time` unscaled, what cancels it, the
`.has-open-popup` convention); `src/priel-context-bin.c` (the existing implementation — this phase
does not duplicate it, it extracts what is common or leaves the context bin alone with a reason);
`behaviour/ebb.h` and `behaviour/ebb-haptics.h`.

## Files

`behaviour/ebb-long-press.{c,h}`, `behaviour/tests/long-press.c`,
`demo/prototypes/long-press-demo.c` (MIT, `-Dexamples=true`, not installed, with a `--self-test`).

Nothing in `src/`. This is an internal `ebb_` helper with no public API and no widget, exactly as
`ebb-swipe-tracker` is. If a Priel widget later wants it, that widget exposes a Priel-named
property; `Ebb*` never appears in a public header (AGENTS.md, hard rule).

**Not in this phase:** `demo/` proper and `docs/design/demo.md`. Preset 12 lands in P65.

## What it does

1. **Fires once** at `gtk-long-press-time` after the press, unscaled — the setting is the person's,
   and `priel-context-bin.c` already treats it that way.
2. **Cancels** on movement past GTK's drag threshold, on a second touch, on the sequence being
   claimed by another gesture, and on the widget being unmapped. Each cancellation is a test.
3. **Fires the haptic** `long-press` through P06 at the moment it fires, once, never on cancel —
   and at most one per threshold crossing per touch, per `docs/design/touch-arbitration.md`
   point 8.
4. **Reports whether the press was consumed**, so the caller can suppress the click that would
   otherwise follow the release. A long press that also activates the button is the bug this
   helper exists to prevent.
5. **Says nothing about the keyboard.** The HIG rule stands: a long press is never the only path to
   an action. Enforcing that is the consumer's job, but the helper's documentation comment states
   it, and the demo prototype shows the key path beside the gesture.

## Fixed by rule

- No number is written in this file that GTK already has. `gtk-long-press-time` is read from the
  settings, not cached at construction — a change while the app runs takes effect at the next press.
- Touch and pointer: a held primary button is the same gesture, as GTK's own `GtkGestureLongPress`
  has it. Decide from the existing code whether this wraps `GtkGestureLongPress` or drives the
  clock itself; wrapping is the default and a re-implementation needs a reason in the commit.
- No visuals, no string, no CSS. `behaviour/` is MIT and carries none of those by its own rules.

## Gate

```bash
./dev/gates.sh core
./dev/headless-run -- meson test -C build --suite behaviour   # every test of behaviour/
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-long-press-demo --self-test
! grep -rn '500\|750\|1000' behaviour/ebb-long-press.c
d=$(mktemp -d) && meson install -C build --destdir "$d" --quiet && ! grep -rn 'Ebb' "$d" --include='*.h'   # installed headers only
./dev/check-symbols.sh
```

- **behaviour tests:** it fires at the setting's value and not before; a changed setting changes
  the next press; each of the four cancellations cancels; the consumed flag is set when it fired
  and clear when it did not; the haptic fired exactly once.
- **arbitration:** the rows of `docs/design/touch-arbitration.md`'s vector table that name
  `EbbLongPress`, as tests — above all a control that has both this helper and a
  `PrielContextBin` ancestor, where exactly one of them may act.
- **the duplicate check:** either `priel-context-bin.c` now uses this helper, or the report says in
  one sentence why it cannot. Two long-press implementations in one tree is a defect this phase
  either fixes or documents.

Append to the report: whether `GtkGestureLongPress` was enough, and what it is missing if not.

## Report

- `GtkGestureLongPress` was enough for the time (reads `gtk-long-press-time` per press, unscaled), the drag-threshold cancel, the second-touch cancel and the denied sequence. It lacks the unmap cancel, the haptic, the consumed flag and a begin when another gesture claims in the capture phase; `EbbLongPress` adds those (a capture-phase legacy controller clears the flag at the next press).
- `PrielContextBin` does not use the helper: it has no timer of its own, `GtkPopoverBin` opens the menu on its own long press, so there is no second implementation to merge.
- The gate line `! grep -rn 'Ebb' src/*.h` fails on main already (`priel-adwaita-preset.h`, `priel-swipe-bin-private.h` name `Ebb` types). It should read the installed public headers only.
- P50 point 8 names `src/priel-context-bin.c:194`, which is `fire_haptic`; unchanged here.
