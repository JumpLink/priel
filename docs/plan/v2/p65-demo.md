# P65 — The eight presets built, the screenshots, the metainfo

Status: superseded 2026-12-09 by P73 ([the remaining-work plan](../README.md)): each build phase puts its widget into an app and the self-test
Executor: `paid-sonnet` · Needs: P52, P54, P56, P58, P60, P61, P62, P63, P64 · Unblocks: P66

**Goal.** The demo is complete as the revision of `docs/design/demo.md` describes it: presets 7 to
14, their states, their strings in English and German, the arbitration scene, and the screenshots
taken by one command. This is the phase where the eight blocks stop being eight prototypes and
become one thing Pascal can hold.

**Read first:** `docs/design/demo.md` in its P64 revision — structure, strings, presets, states,
sizes, the screenshot list and the captions. Nothing here is yours to choose. A gap there means
stop and report. Then each block's own spec for the widget's API, and
`docs/design/touch-arbitration.md` for the arbitration scene's cases.

## Files

`demo/` — the window and its `.ui`, one builder per new scene, `demo/main.c` (`--scene` 7 to 14
and the new states), the preferences dialog as P64 specified it,
`demo/eu.jumplink.PrielDemo.metainfo.xml.in` (description, screenshots, captions), `po/` (every
new msgid, German catalogue complete, nothing orphaned), `dev/screenshot.sh` (the new names, in
the list `demo.md` gives), `tests/demo-presets.c` and `tests/demo-touches.c` (extended, not
replaced).

`demo/prototypes/` is **removed** in this phase. The eight prototypes existed so eight parallel
phases would not fight over one preset table; once their presets exist, a second copy of each
widget's demonstration is a second thing to keep working. Delete them, and `-Dexamples=true`
along with them if nothing else uses it.

## What has to be true

1. **Presets 0 to 6 are unchanged**, except where P64's revision lists a change with its reason.
   Every existing `--scene` and `--state` invocation in `dev/screenshot.sh`, in the tests and in
   the metainfo still produces what it produced before.
2. **Eight presets, eight blocks**, each reachable as `--scene N` and each with the states
   `demo.md` names.
3. **The arbitration scene** exists in the form P64 chose, and every row of
   `docs/design/touch-arbitration.md`'s vector table is reachable from it by hand.
4. **German is complete.** Every msgid has a translation; `msgfmt --statistics` reports no
   untranslated and no fuzzy entry. Strings `demo.md` marks as gone are gone from `po/`.
5. **One command takes the screenshots**, at the sizes and names `demo.md` lists, and the
   metainfo validates with exactly the screenshots and captions it specifies.
6. **No widget is changed here.** If a preset cannot be built from a widget's public API, that is
   a defect of the build phase, reported as such — not patched from the demo.

## Gate

```bash
./dev/gates.sh core display a11y visual
./dev/variants.sh all -- ./dev/gates.sh a11y visual
for n in 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do
  ./dev/headless-run --size 360x740 -- ./dev/screenshot.sh scene-$n /tmp/scene-$n/ || exit 1; done
./dev/headless-run --size 360x740 -- ./dev/screenshot.sh all /tmp/shots/
msgfmt --statistics -o /dev/null po/de.po 2>&1 | grep -qv 'untranslated\|fuzzy'
appstreamcli validate --pedantic build/demo/eu.jumplink.PrielDemo.metainfo.xml
test ! -d demo/prototypes
./dev/check-symbols.sh && ./dev/girs-check.sh
```

- **presets:** `tests/demo-presets.c` asserts every preset builds, at 360×740 and at the widest
  size `demo.md` names, and that each state of each preset renders.
- **touches:** `tests/demo-touches.c` covers the new scenes — one injected trace per block proving
  its gesture reaches the widget through the demo's own hosting, plus the arbitration scene's
  cases.
- **visual:** the screenshots are taken in light, dark, high contrast and RTL without a failure;
  the metainfo's set matches the file list `demo.md` gives, with no extra and none missing.
- **a11y:** every new scene passes the a11y gate, and every gesture in it has the key or menu path
  its spec promised.

Append to the report: anything a block's public API made awkward to host, as a line each. That
list is what P66 asks Pascal about.
