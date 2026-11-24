# P28 — Curlew review and device check

Status: open
Executor: `paid-opus` + Fable, then **Pascal** with the 6T · Needs: P27 · Unblocks: P29

**Goal.** The widgets passed their own reviews in a demo built for them. This asks whether they
hold in an app that was not shaped around them.

**Read first:** `docs/design/adwaita-vocabulary.md` and the three widget specs.

## The review

`docs/design/reviews/curlew.md`, from P27's screenshots in light, dark and high contrast:

- Do Curlew's rows — avatar, unread badge, two lines of text — still align once they sit in a
  swipe bin? Is the icon inset right against *these* rows, not the demo's?
- Are the roles honest: is anything red that can be undone trivially, anything accent-coloured
  that destroys?
- Does the refresh gap sit correctly under Curlew's header bar and next to its sidebar?
- Did the integration add a margin, a colour or a class to make a Priel widget fit? Each one is
  a defect in the widget's spec, not a patch to keep.

A defect that needs a hook in a widget re-opens that widget's spec phase.

**Pascal, on the device:** Curlew before and after, side by side — the C widgets are not worse
anywhere, and one subjective line per scene goes into `docs/results/`.

## Gate

```bash
grep -c '^Defect (open):' docs/design/reviews/curlew.md    # 0
grep -c '^Signed off: ' docs/design/reviews/curlew.md      # 1, written by Pascal
```

Review rounds and every defect a person found that the gates missed go into
`docs/results/ai-log.md` — this is the experiment's own data.
