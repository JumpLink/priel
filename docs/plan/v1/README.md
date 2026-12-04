# Priel v1 — `@gjsify/adwaita-extended` moves into Priel

Every widget of `@gjsify/adwaita-extended` gets a C counterpart in Priel, and the TypeScript
package runs out. The authority is [decision 0009](../../decisions/0009-all-widgets-in-c.md),
decided 2026-12-04. It replaces the C/TypeScript rule of
[decision 0006](../../decisions/0006-adwaita-extended-migration.md); 0006's migration mechanism
(a thin TS subclass of the C type under the same name) still holds.

**When phases may start.** The composer (P41, P42), the two general widgets (P87, P88) and Priel
on Windows and macOS (P89) start now. Everything that changes an app waits: P43 for P89, the
task, calendar and board widgets for P26, which brings `@girs/priel-0` to the apps. P29 no longer
gates v1.

[v0's README](../v0/README.md) owns the shared rules, the executor legend (**S** `paid-sonnet`,
**F** `paid-opus` with Fable, **P** Pascal) and the gate conventions. They apply unchanged,
including rule 1 (an S phase makes no visual decision) and rule 8 (every phase appends a row to
`docs/results/ai-log.md`). Decision 0008 holds: the orchestrating session signs a spec, Pascal
tests the result.

| P | Phase | By | Needs | Delivers |
|---|---|---|---|---|
| [41](p41-composer-spec.md) | `PrielMessageEntry` + `PrielComposerBar` spec | F | — | spec, references, motion table |
| [42](p42-composer.md) | The composer, built | S | 41 | two widgets in `src/` |
| [43](p43-lotsman-composer.md) | Lotsman uses the composer | S | 42, 89 | its hand-written composer reduced |
| [87](p87-chip-pane-spec.md) | `PrielFilterChip` + `PrielAdaptivePane` spec | F | — | spec, state and motion tables |
| [88](p88-chip-pane.md) | Chip and pane, built | S | 87 | two widgets in `src/`, demo pages |
| [89](p89-windows-macos.md) | Priel builds and passes core on Windows and macOS | S | — | CI jobs, haptics no-op |
| [40](p40-task-row.md) | Reminder's `TaskRow` on `Priel.SwipeBin` | S | 26 | the TS `SwipeRow` deleted |
| 90 | Task and source widgets spec: `DueChip`, `ColorCheck`, `SourceBadge`, `SourceList`, `TaskRow` | F | 26 | spec |
| 91 | Task and source widgets, built; Reminder switches | S | 90, 40 | five widgets in `src/` |
| 92 | `calendar-layout` geometry in C, its vectors as C tests | S | 26 | internal geometry, no widget |
| 93 | Calendar spec: `CalendarEvent`, `MonthGrid`, `TimeGrid`, `AgendaList` | F | 92 | spec |
| 94 | Calendar, built; Reminder and Curlew switch | S | 93, 89 | four widgets in `src/` |
| 95 | Board spec: `BoardCard`, `BoardColumn`, `KanbanBoard` | F | 26 | spec |
| 96 | Board, built; Reminder switches | S | 95 | three widgets in `src/` |
| 97 | Final adwaita-extended release, deprecated on npm | S | 43, 88, 91, 94, 96 | the package's README points to `@girs/priel-0` |

Phases without a link get their file when they can start.

```
composer    41 → 42 → 43 ← 89
chip, pane  87 → 88
platforms   89
tasks       26 → 40 → 91 ← 90
calendar    26 → 92 → 93 → 94 ← 89
boards      26 → 95 → 96
end         43, 88, 91, 94, 96 → 97
```

At most one F phase runs at a time (one Fable agent). 41 and 87 therefore run one after the other;
89 runs beside either.

## What needs Pascal

| Phase | What |
|---|---|
| ~~before any~~ | ~~the five questions in decision 0006~~: answered 2026-11-25 |
| ~~before any~~ | ~~the three questions in decision 0009~~: answered 2026-12-04 |
| 42, 88 | the demo pages on the 6T |
| 43, 91, 94, 96 | the app on the device, as v0's review phases do |
| 97 | the npm deprecation and the final release (publishing) |
