# P19 — Pull to refresh: can stock GTK do it?

Status: done 2026-11-25
Executor: `paid-sonnet` · Needs: P04 · Unblocks: P20

**Goal.** Answer the riskiest question of v0 early and cheaply, before any design effort goes
into it: can a widget claim a downward pull at the top of a `GtkScrolledWindow` without breaking
scrolling, using public API only? `GtkScrolledWindow` reports `edge-overshot` once, draws its own
overshoot glow, and offers no overscroll API (upstream candidate G1).

**No visuals.** The content moves down 1:1 and nothing else is drawn. This is a throwaway.

## Files

`demo/prototypes/refresh-spike.c` (standalone, MIT, `-Dexamples=true`, not installed) with a
`--self-test`; `docs/decisions/0002-refresh-feasibility.md`.

## What to try

A vertical tracker in the **capture** phase on a wrapper around the scrolled window. It claims
only when the adjustment sits at its lower bound and the first movement past the 16 px threshold
points down. Hosts: a 1,000-row `GtkListView` and a `GtkListBox`, each inside
`GtkScrolledWindow`.

## Self-test, by injected traces

| Trace | Must happen |
|---|---|
| pull down at the top | claimed; content follows |
| drag down while scrolled 300 px | the list scrolls; no claim |
| drag up at the top | the list scrolls; no claim |
| fling the list to the top, finger lifted | kinetic scrolling ends; no claim |
| pull down 40 px, then up past the origin | recorded: does scrolling resume in the same touch? |
| horizontal drag on a nested horizontal scroller | the inner one scrolls |
| pull down while GTK's overshoot glow would show | recorded with a screenshot: do both appear? |
| a 1,000-row fling after ten pulls | frame intervals within the P03 statistics of an untouched list |

## Gate

```bash
./dev/gates.sh core
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-refresh-spike --self-test
grep -cE '^Status: (go|no-go)$' docs/decisions/0002-refresh-feasibility.md    # 1
```

The decision file states go or no-go, the table above with what was observed, and every public
API the approach leans on. **No-go passes this phase.** Then P20 and P21 are skipped, the demo's
scene 3 and Curlew ship without pull to refresh, and the evidence is listed in the report as a
follow-up for werkstatt's upstream log (G1). A go that needs a private symbol, a patched GTK or a
timing hack is a no-go.
