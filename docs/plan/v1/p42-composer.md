# P42 — The composer, built

Status: done 2026-12-04 — `PrielMessageEntry` and `PrielComposerBar`, slots packed as in `GtkActionBar`
Executor: `paid-sonnet` · Needs: P41 · Unblocks: P43, P97

**Goal.** `PrielMessageEntry` and `PrielComposerBar` in `src/`, LGPL-2.1-or-later, in the GIR, with
the German catalogue complete in the same commit.

**Read first:** `docs/design/composer.md` — the API, the state table, the motion table, the CSS
nodes. It is complete by its own gate; anything you would have to choose is a gap: stop and report.

## Files

- `src/priel-message-entry.{c,h}`, `src/priel-composer-bar.{c,h}`, both in `src/meson.build` and
  the GIR's sources.
- `tests/` — the `core` suite for the key table and the height range, `display` for growth under
  injected typing, `a11y` for the names and the 200 % text case, `visual` reftests for every row
  of the state table.
- `po/priel.pot` regenerated, `po/de.po` complete. The only strings Priel owns here are its own
  fallbacks; an action's words come from the host, by API.

The key decisions and the height range must agree with `chat-entry-rules.ts`'s pure functions,
which have Node tests already: port those as C vectors, the way P02 ported `swipe-rules`.

## Gate

```bash
./dev/gates.sh
meson test -C build --suite core --suite introspection --print-errorlogs
./dev/headless-run -- meson test -C build --suite display --suite a11y --suite visual --print-errorlogs
msgfmt --check --statistics po/de.po -o /dev/null
```

Plus a GJS smoke line, as P09 established: construct both types once through
`gi://Priel?version=0`.

No visual decision here. A margin guessed because a test passed anyway is a gate failure.
