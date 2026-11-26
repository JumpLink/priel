# P08 — Back swipe versus row swipe: the verdict

Status: deferred to P16 (Pascal, 2026-11-25): provisional rules from decision 0001
Executor: **Pascal**, on the OnePlus 6T · Needs: P07 · Unblocks: P13

**Goal.** Decide the arbitration rule with a thumb. No headless run can tell whether an
arbitration is predictable; this is the one gate in the plan that nothing else can stand in for.
`PrielSwipeBin`'s API is not written before it.

## Session (about 40 minutes)

1. Start the prototype as `dev/device.md` says.
2. Use each rule for ten minutes, left-to-right and right-to-left: archive rows on the root
   page, push, swipe rows on the pushed page, swipe back, reverse a swipe halfway.
3. Answer in `docs/decisions/0001-back-swipe-vs-row-swipe.md`:
   - Which rule is predictable after ten minutes? Which one produced a wrong action?
   - Under rule 1: is "this row has one action fewer on a pushed page" confusing or invisible?
     Automatic or explicit?
   - Does the answer hold in RTL?
   - Is the decision per page or per row?
4. Haptics, same sitting: `haptics-fire` for each of the five events — does each one vibrate, and
   is the `armed` tick distinct from `commit`? Swipe to armed and back: exactly one tick?
   Correct the map in `docs/haptics.md` by feel.

## Gate

```bash
grep -c '^Status: decided' docs/decisions/0001-back-swipe-vs-row-swipe.md    # 1
grep -c '^Rule: [123]' docs/decisions/0001-back-swipe-vs-row-swipe.md        # 1
grep -c 'P08' docs/results/*.md                                             # ≥ 1: the session's row
```

The file ends with one paragraph headed **API consequence**: which properties `PrielSwipeBin`
gets (two action properties or one; automatic or explicit), written so that P13 can cite it.
An F agent may word that paragraph from Pascal's notes; it may not choose the rule.

If the rule is not 1, concept §8.1 and upstream candidate A3 need an update in werkstatt — a
follow-up for Pascal, not an edit from this repository.
