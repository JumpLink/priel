# Priel v1 — plan stub

What `@gjsify/adwaita-extended`'s migration adds **after** v0. P40 does not start before
[P29](../v0/p29-verdict.md) is done. The composer phases P41–P43 run ahead of it, with Lotsman as
their first consumer ([amendment 2026-12-02](../../decisions/0006-adwaita-extended-migration.md#amendment-2026-12-02-the-composer-goes-first)).

The authority is [decision 0006](../../decisions/0006-adwaita-extended-migration.md), decided
2026-11-25: Pascal accepted all five points as proposed. The amendment of 2026-12-02 lifts the
P29 and the Windows/macOS wait for P41–P43: Lotsman uses the Priel composer on Linux and keeps
adwaita-extended's `ComposerBar` where Priel does not build.

[v0's README](../v0/README.md) owns the shared rules, the executor legend (**S** `paid-sonnet`,
**F** `paid-opus` with Fable, **P** Pascal) and the gate conventions. They apply unchanged, including
rule 1 (an S phase makes no visual decision) and rule 8 (every phase appends a row to
`docs/results/ai-log.md`).

| P | Phase | By | Needs | Delivers |
|---|---|---|---|---|
| [40](p40-task-row.md) | Reminder's `TaskRow` on `Priel.SwipeBin` | S | P29 | the TS `SwipeRow` deleted |
| [41](p41-composer-spec.md) | `PrielMessageEntry` + `PrielComposerBar` spec | F | — | spec, references, motion table |
| [42](p42-composer.md) | The composer, built | S | 41 | two widgets in `src/` |
| [43](p43-lotsman-composer.md) | Lotsman uses the composer | S | 42 | its hand-written composer reduced |

```
swipe row   P29 → 40
composer          41 → 42 → 43
```

40 and 41 can run in parallel.

## What needs Pascal

| Phase | What |
|---|---|
| ~~before any~~ | ~~the five questions in decision 0006~~: answered 2026-11-25 |
| 41 | sign-off on the spec |
| 42, 43 | sign-off on a review with the device in hand, as v0's review phases do |

## Not in v1

`FilterChip` and `AdaptivePane` stay TypeScript and are upstream questions, not phases
(decision 0006, question 2). The calendar, board, task and source widgets stay TypeScript for
good — that is the concept's §5 boundary, which this plan does not move.
