# P29 — Run B and the first verdict

Status: open
Executor: **Pascal** · Needs: P25, P28 · Unblocks: P30 and everything after v0

**Goal.** Configuration B — Priel on stock GNOME mobile — measured against the frozen
tolerances and read per concept §3.6.

## Steps

1. Run B on the 6T: the demo's presets 1 to 6 with the probe and the trace corpus, the camera for
   touch to photon, Curlew for the scenes it has.
2. One row in `docs/results/`, a subjective rating per scene kept apart from the numbers.
3. A verdict paragraph naming which of the four outcomes of §3.6 applies. A failing metric names
   its layer and becomes a follow-up for werkstatt's upstream log.

## Gate

```bash
grep -cE '^\| .* \| B \|' docs/results/*.md     # ≥ 1
grep -l '^## Verdict' docs/results/*.md | wc -l             # ≥ 1
grep -L '^Status: done' docs/plan/v0/p[0-2]*.md             # only p29 and phases skipped with a recorded reason
```

**v0 is done** when Curlew has deleted its hand-written versions (within what decision 0004
allows), each block has its accessibility tests, the German catalogue is complete, and the
result log has one run each for R, A and B. Nothing from the concept's P1 catalogue starts
before that.

The concept's §9 named Reminder and Curlew; Pascal narrowed the first consumer to Curlew.
Reminder's task list follows after the verdict, as the proof that the API fits an app it was not
shaped around. Runs C and D and the showcase (P30) are what make the verdict readable, not what
makes v0 done.
