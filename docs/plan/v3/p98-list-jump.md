# P98 — The list jumps while scrolling

Status: fixed in code (2026-12-10): reproduced from Pascal's recording -- a list view re-anchors mid-flight on a row whose height it had only estimated, the write lands inside the frame, and the next fling tick wrote the stale origin's curve over it (+522 px in one frame on the 6T); waits on the 6T deploy and Pascal's feel (G1)
Executor: `paid-sonnet` (or `go`, verified by the orchestrating session) · Needs: — · Unblocks: G1

**Goal.** Pascal, 2026-12-06, on the 6T with the demo on `main` (`7b2758b`): "die Liste springt
manchmal ein bisschen beim Scrollen" — the list sometimes jumps a little while scrolling. Find
the input that makes it jump, make a test that fails on it, fix it, and hand Pascal a build that
no longer jumps.

**No spec phase.** No value is chosen. A fix that would need a new threshold or delay stops and
reports, because the preset's values are the vocabulary file's (rule 3).

**Read first:** `src/priel-scroll-view.c` (`drag_update_cb` and the claim, `press_delay_cb` and
`press_claim`, `release_drag`, `settle_axis`), `docs/design/scroll-view.md`,
`docs/plan/v2/p72-scroll-stutter.md` (how P72 measured on the device and why one compositor per
probe run), `dev/device.md`, `demo/priel-probe.c` (the CSV columns: frame, frame_time_us,
presentation_us, event_time_ms, event, x, y, value, handed, claim, engine), `bench/` and its
traces.

## Where to look first

These are candidates from reading the code, not findings. Each one is either reproduced by a
trace or ruled out by one, and the report says which.

1. **The claim's first step.** At the claim the dominant axis's offset becomes ±threshold
   (`gtk-dnd-drag-threshold`). If the first event past the threshold is already well past it,
   because the touchscreen batched events or the finger moved fast, the first `apply_drag` moves
   the content by the whole surplus in one frame.
2. **The axis that loses.** Dominance is decided once, on the event that crosses the threshold.
   A drag that starts diagonally and turns may carry the other axis's distance into the claim.
3. **Catching a coast.** A finger that lands on a list still coasting: the coast stops, the
   drag starts from the stopped value, and a frame between them may still apply the coast.
4. **The end of the content.** The band (P69, P78's `ebb_edge_damp`) handing over to a new drag
   while it settles.

## How

- First, try without the device: synthetic traces in `bench/traces/` that cover each candidate
  (a slow start that crosses the threshold in one batched step; a diagonal start; a catch during
  a coast; a drag during a band settle), replayed through `bench/inject` against the Contacts
  app. A jump shows as a frame whose `value` step is out of line with the finger's `y` step.
- If no trace reproduces it, ask the orchestrating session for Pascal's recording: demo menu
  **Record Measurements**, scroll Contacts until it jumps, stop. The file lands in
  `~/.local/share/recordings/` on the phone. Analyse it with `bench/analyse.py`, find the frame,
  and turn the input around it into a trace.
- Fix it in `src/` or `behaviour/`, wherever the cause sits. The trace that showed it becomes a
  test in the `display` suite that fails before the fix.

## Gate

```bash
./dev/gates.sh
```

- The new test fails on `main` and passes with the fix; the report shows both runs.
- The existing scroll tests, P72's and P74's included, stay green.
- Deployed to the 6T per `dev/device.md`. Pascal's feel is the last check and comes in G1.

Append the ai-log row. If the cause is GTK's (event batching, the drag gesture's coordinates), the
report adds an entry for werkstatt's upstream log.
