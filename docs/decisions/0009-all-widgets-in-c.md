Status: proposed 2026-12-04 — waits for Pascal's answers below

# 0009 — Every adwaita-extended widget moves into Priel, in C

Date: 2026-12-04 · Written by the orchestrating session · Replaces point 1 of
[0006](0006-adwaita-extended-migration.md); affects the concept's §2 and §5, the v1 plan and
decision 0004 point 2

## Question

0006 split `@gjsify/adwaita-extended` by a rule: C for what runs per frame or per event or could
go upstream, TypeScript for app domain. Twelve of the 18 widgets stayed in TypeScript.

Pascal, 2026-12-03: "eigentlich würde ich gerne ganz auf @gjsify/adwaita-extended verzichten oder
es zumindest so umsetzen, dass es auch von anderen apps in anderen sprachen genutzt werden kann,
also c wie gtk selbst, vllt lassen wir daher alle neuen widgets nach priel wandern?"

The argument 0006 did not weigh: a widget in TypeScript serves GJS apps only. A widget in C with
a GIR serves C, Python, Rust, Vala and GJS, as GTK and libadwaita do. 0006's rule saved porting
work; it did not make the widgets better. A calendar grid or a task row is just as useful to a
Python app as a swipe row is.

## Proposal

1. **All widgets go to Priel, in C.** That is every widget 0006 counts, and the geometry in
   `@gjsify/calendar-layout` (`packages/gjs/calendar-layout`, about 14 KB of TypeScript) that
   `MonthGrid`, `TimeGrid` and `AgendaList` stand on. The geometry is ported, not reinvented: its
   tests become C tests with the same vectors, as P02 did for `swipe-rules`.
2. **One library, two kinds of widget, said in the docs.** Each widget's spec names its kind:
   - *Upstream candidate*: a general touch or HIG pattern that could move into GTK or libadwaita
     by swapping its prefix (`SwipeBin`, the composer, `FilterChip`, `AdaptivePane`). These keep
     every rule in `AGENTS.md` as written.
   - *App pattern*: calendar, board, task and source widgets. Adwaita has no counterpart and no
     upstream path. They follow the HIG and the vocabulary rule all the same.

   A second library would double the GIR, the `@girs/*` package, the Flatpak module and the
   gates for no reader's benefit.
3. **The helper modules follow their widgets.** The rule modules that decide behaviour
   (`swipe-rules`, `chat-entry-rules`, `board-rules`, `month-rules`, `time-grid-rules`,
   `agenda-rules`, `due-state`, `size-class`) become C, with their Node vectors as C tests.
   Formatting (`calendar-format`, `source-names`, `priority-marks`) goes to C where a widget
   shows it, and through GLib's date formatting, never a hand-written table.
4. **`@gjsify/adwaita-extended` ends.** When the last widget has its C counterpart, the package
   gets one final release whose README points to `@girs/priel-0`, and npm marks it deprecated.
   Until then it keeps working: each port replaces a TS widget with a thin subclass of the C type
   under the same name (0006's mechanism), so Curlew and Reminder bump without code changes.
5. **Curlew and Reminder use `@girs/priel-0`.** P26 plans this already.

## What changes against 0006 and the concept

- **Strings.** 0006 said "no string moves": Priel takes action titles by API. That holds for app
  words ("Complete", "Postpone"). App-pattern widgets have words of their own ("All day",
  "+3 more", weekday and month names). Those move into the `priel` domain with an English msgid
  and the German entry in the same commit. The `gjsify-adwaita-extended` domain ends with the
  package.
- **Colour.** Calendar and source widgets show the user's calendar colour (`tint.ts`). That is
  data passed in by API, not a Priel palette colour, so the vocabulary rule stands. The tint's
  contrast rule goes into the spec.
- **Platforms.** Curlew ships on Windows and macOS. A Curlew widget can lose its TS version only
  once Priel builds and passes its core suite there. 0006 question 3 said this for the composer;
  it now covers every widget Curlew uses. Haptics stay a no-op off Linux. Reminder is
  Linux-only, so its widgets do not wait.
- **Licence.** Unchanged from 0006: code translated from the MIT TS package into `src/` becomes
  LGPL-2.1-or-later. Pascal holds the copyright of every commit in that package.
- **The concept.** §2 (non-goals) and §5 lose the line that keeps calendar, kanban, task and chat
  widgets in adwaita-extended. That edit happens in werkstatt, in the commit that accepts this
  decision.

## Order

Each step is one phase, numbered when this is accepted. Upstream candidates come first, the
largest app patterns last.

| Step | Widgets | Consumer that proves it |
|---|---|---|
| M1 | composer: `ChatEntry`, `ComposerBar`, `ChatActionButton` (p41–p43 as planned) | Curlew, Lotsman |
| M2 | `FilterChip`, `AdaptivePane` | Curlew |
| M3 | `TaskRow` on `PrielSwipeBin` (p40), `DueChip`, `ColorCheck`, `SourceBadge`, `SourceList` | Reminder |
| M4 | calendar: the `calendar-layout` geometry, `CalendarEvent`, `MonthGrid`, `TimeGrid`, `AgendaList` | Reminder, Curlew |
| M5 | boards: `BoardCard`, `BoardColumn`, `KanbanBoard` | Reminder |
| M6 | final adwaita-extended release, Windows/macOS check for Curlew's widgets | — |

Every widget gets a spec in `docs/design/`, reftests for its states and the a11y suite before it
counts as done. Decision 0008 holds: the orchestrating session signs the specs, Pascal tests the
result.

## What Pascal must decide

1. **The rule:** every widget in C in Priel, adwaita-extended runs out. My reading: yes.
2. **The P29 gate.** 0006 point 5 holds the v1 phases until the first verdict, and P29 waits on
   the device runs P16, P23 and P31. Keep it, or let M1 and M2 start now? My reading: let M1 and
   M2 start. They are upstream candidates and need no consumer change. M3–M5 wait for P26, which
   brings `@girs/priel-0` to the apps.
3. **Windows and macOS** become a Priel requirement before Curlew drops a TS widget. My reading:
   yes, and as its own phase before M4, since Curlew needs the calendar there.

## Consequences if accepted

- 0006 keeps points 2 to 5 where they do not contradict this. Its classification table becomes
  history; the order above replaces it.
- `docs/plan/v1/README.md` gains the M phases with numbers.
- werkstatt: the concept's §2 and §5, and one line in the upstream-candidates log that the app
  patterns are Priel's but not upstream candidates.
- gjsify: adwaita-extended's README gains a line per ported widget, written in the gjsify repo in
  the phase that ports it.
