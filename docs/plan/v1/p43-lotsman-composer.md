# P43 — Lotsman uses the composer

Status: open — **blocked: P42**
Executor: `paid-sonnet` · Needs: P42 · Unblocks: nothing in v1

**Goal.** Lotsman's chat widget writes its messages in `PrielComposerBar`, and the part of its own
composer that duplicated the widget is gone. The code lands in `projects/lotsman` under its own
`AGENTS.md` and gates — never from here, never one commit across a submodule boundary.

Lotsman is the first consumer on purpose (decision 0006, amendment 2026-12-02), and this phase is the test that matters: its
`composer.ts` was written independently of `@gjsify/adwaita-extended` and arrived at the same
shape for the same measured reasons (a `Gtk.TextView` capped by a scroller, a drawn placeholder,
one icon-only button whose content swaps, Enter-sends in a pure function). A C widget that fits
both is general; one that fits only the package it came from is not.

**Read first:** `docs/design/composer.md`; lotsman's `AGENTS.md`,
`packages/widget/src/composer.ts` and its ADR 0001 (the widget/host split);
[decision 0006](../../decisions/0006-adwaita-extended-migration.md).

## Steps

1. The entry, the placeholder, the growth cap and the Send/Stop button come from Priel. The
   rounded card is the bar's.
2. **What stays lotsman's:** the config row (model, effort, mode) and the status line go in the
   bar's slots, not into Priel. `composerView`'s decision about whether Send may be pressed stays
   in `@lotsman/core` — that is its ADR 0001 split, and Priel makes no such decision.
3. `@girs/priel-0` as a peer dependency beside lotsman's other `@girs/*`; Priel as a module in
   its Flatpak manifest, as P26 did for Curlew.
4. Delete the duplicated code rather than leaving it beside the new widget. Keep the file
   comment's *measurements* — they are why the widget looks as it does — and drop the parts that
   describe code that no longer exists.
5. **Where Priel does not build** (Windows and macOS today), Lotsman keeps
   `@gjsify/adwaita-extended`'s `ComposerBar` behind one seam of its own: one place picks the
   implementation, and the rest of the app does not know which one it got.
6. Lotsman is `LGPL-3.0-or-later` in its widget package and loads an LGPL-2.1-or-later library:
   compatible, nothing to relicense. Record it in one line rather than leaving it to be asked.

## Gate

```bash
# in projects/lotsman, per its AGENTS.md:
gjsify foreach -A check && gjsify foreach -A lint
gjsify workspace @lotsman/widget test
! grep -n 'placeholder\|ScrolledWindow' packages/widget/src/composer.ts   # both now Priel's
```

Plus lotsman's own screenshot path for a UI change, headless, under `./dev/headless-run` or its
equivalent there.

**Stop and report** if the bar's slots cannot host the config row without Priel learning what a
model picker is. That is the boundary; widening Priel to fit one app is the failure, not the fix.
