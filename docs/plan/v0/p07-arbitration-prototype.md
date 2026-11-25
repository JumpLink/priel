# P07 — Back swipe versus row swipe: the prototype

Status: done 2026-11-25 (the on-device version line is run in P08, step 1: the executor did not deploy)
Executor: `paid-sonnet` · Needs: P04, P06 · Unblocks: P08

**Goal.** A throwaway program on the 6T that lets a thumb compare arbitration rules.
`AdwNavigationView` pops on a one-finger swipe towards the right (mirrored in RTL); a leading
row action is the same movement. This runs as early as the tracker allows because its verdict
decides `PrielSwipeBin`'s API.

**This is a behaviour prototype, not a design.** Flat `--accent-bg-color` under the row, no icon,
stock rows. Nothing in it is a precedent for how the widget looks — say so in the file's header
comment.

**Read first:** werkstatt `docs/workstation/oneplus-vibeos.md` (how to reach the device).

## Files

- `demo/prototypes/arbitration.c` — standalone, MIT, built with `-Dexamples=true`, not installed.
  An `AdwNavigationView` with a root page and one pushed page, three rows on each, row content
  following the finger through `EbbSwipeTracker`, settling with `AdwSpringAnimation` on the
  navigation spring with the release velocity (the feel must be honest). One `armed` tick through
  P06. A header-bar menu switches rule and text direction at runtime.
- `dev/device.md` — the **one** way to build and start a Priel binary on the 6T, with the exact
  commands. No host names, addresses or credentials in the file.
- `docs/decisions/0001-back-swipe-vs-row-swipe.md` — the skeleton Pascal fills in: protocol,
  questions, `Status: open`.

## Rules to switch between

1. **Navigation outranks row actions** (the concept's proposal). On a page that can pop, the row
   does not claim the direction that pops. Two variants: *automatic* (the row finds its
   `AdwNavigationPage` and asks `adw_navigation_view_get_previous_page` and `can-pop`) and
   *explicit* (the app leaves that side without an action).
2. **Row inside, navigation from the edge**: the row claims inside its bounds except in a strip
   along the screen edge.
3. **First mover**: both trackers run; the row is a descendant in the bubble phase, so it claims
   first at the shared 16 px threshold.

## Gate

```bash
./dev/gates.sh core
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-arbitration --self-test
```

`--self-test` injects traces and checks the log: under rule 1 on the pushed page a pop-direction
trace pops the page and no row moves; on the root page the row moves; under rule 3 the row moves
and the page stays; in RTL every outcome is mirrored. Then, per `dev/device.md`, the binary
starts on the 6T and prints its version — paste that line into the report.
