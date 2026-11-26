# P22 — The list, its presets and the screenshots

Status: done 2026-11-26
Executor: `paid-sonnet` · Needs: P14, P18, P21 · Unblocks: P23

**Goal.** The demo is complete as `docs/design/demo.md` describes it in its revision of
2026-11-26: one list with all three widgets on every row, Things to Try, Preferences, and the
presets behind `--scene`. Its screenshots are taken by one command.

**Read first:** `docs/design/demo.md` — structure, strings, presets and states, sizes, the
screenshot list and the captions. Nothing here is yours to choose. A gap there means stop and
report.

## Files

`demo/priel-demo-window.c` and its `.ui` (navigation view, bottom sheet, header bars),
`demo/demo-message-list.c` (one builder that takes the switches), the message page and the
preferences dialog under `demo/`, `demo/main.c` (`--scene` 0 to 6 and the states), `demo/scenes/`
(removed), `demo/eu.jumplink.PrielDemo.metainfo.xml.in` (description, screenshots, captions),
`src/priel-swipe-bin.c` and `src/priel-refresh-view.c` (the property `allow-mouse-drag`, below), `po/` (new strings, German complete, the strings `demo.md` lists as gone removed),
`dev/screenshot.sh` (`scene-0`, `home` as preset 0, `home.png` in `all`, the list from `demo.md`),
`tests/` (the two tests below), `docs/screenshots/`, `docs/results/`.

## Content

- One list on the root page of an `AdwNavigationView`, nested row, `PrielContextBin`,
  `PrielSwipeBin`, content, inside a `PrielRefreshView`. Tapping a row pushes its message.
- A widget switched off in Preferences is not built. Presets 1, 4 and 5 hold **stock widgets
  only**, since they measure the platform: the 1,000-row `GtkListView`, the `AdwNavigationView`
  push and swipe back, the `AdwBottomSheet`. Presets 2, 3 and 6 hold the widgets the former
  scenes held, and preset 0 holds all three.
- Every call of `--scene` and `--state` in the phase files P11 to P21, in `dev/device.md` and in
  `dev/screenshot.sh` works unchanged.
- Each state works in every preset that has what it needs. In any other preset the demo ends with
  `priel-demo: unknown scene or state` and a failing exit status.
- A touch that a widget claims never activates the row. A failure of that test is a defect of the
  widget: report it and fix it in `src/`, never in the demo.
- Every gesture in the demo has its keyboard and menu path.
- Nothing is saved. The demo gets no settings schema.
- **`allow-mouse-drag`** (signed off 2026-11-26, [swipe-bin](../../design/swipe-bin.md) decision 15
  and [refresh-view](../../design/refresh-view.md) decision 11). A `gboolean` property, default
  FALSE, on `PrielSwipeBin` and on `PrielRefreshView`, with getter, setter and GIR docs, mirroring
  `AdwSwipeTracker:allow-mouse-drag`. The bin passes it to `ebb_swipe_tracker_set_mouse_enabled`.
  The refresh view's touch-only drag gesture takes the primary mouse button when it is TRUE.
  `PrielContextBin` needs nothing: the secondary button already opens its menu. The demo's
  Preferences gets the sixth switch "Drag with Mouse", off by default and off in every preset. It
  lands here and not in P14 or P21, which are done, and because the demo is its only consumer.
- The platform baseline of preset 1 is taken once more and logged in `docs/results/` beside the
  old one. The tree above the list has changed, and the numbers must say whether that costs
  anything.

## Gate

```bash
./dev/gates.sh
./dev/check-potfiles.sh && msgfmt --check po/de.po -o /dev/null
./dev/screenshot.sh list docs/screenshots/                 # the metainfo set, per demo.md
for f in docs/screenshots/*.png; do magick identify -format '%w %h\n' "$f"; done   # each ≤ 1000×700 logical
appstreamcli validate --no-net build/demo/eu.jumplink.PrielDemo.metainfo.xml
./dev/variants.sh all -- ./dev/screenshot.sh all build/review/gallery/%s/
GTK_DEBUG=invert-text-dir ./dev/screenshot.sh all build/review/gallery/rtl/
./dev/screenshot.sh all build/review/gallery/large-text/ --text-scale=2
./dev/headless-run -- meson test -C build 'demo presets' 'demo touches' 'mouse drag' --print-errorlogs
./dev/headless-run -- build/demo/priel-demo --scene=0 --state=preferences --quit-after=1   # six switches, Drag with Mouse off
for n in 0 1 2 3 4 5 6; do ./dev/headless-run -- build/demo/priel-demo --scene=$n --quit-after=1 || exit 1; done   # exit 0, stderr empty
! ./dev/headless-run -- build/demo/priel-demo --scene=1 --state=end-armed --quit-after=1   # a preset without the widget refuses its state
! ./dev/headless-run -- build/demo/priel-demo --scene=7 --quit-after=1
! grep -rnE 'gschema|g_settings_new' demo/                 # nothing is saved
! grep -nE '^msgid "(Toggle Sidebar|Scenes|Back Swipe|Bottom Sheet|Tides Today)"' po/de.po
```

`demo presets` replaces the old last line, a grep over `demo/scenes/scene-1*`, `scene-4*` and
`scene-5*`. Those files never existed, because the scenes were one generic class, so the line
passed without checking anything. The test builds the window for each preset 0 to 6 and walks the
widget tree at rest, with a message pushed and with Things to Try open. In presets 1, 4 and 5 it
finds no `PrielSwipeBin`, no `PrielContextBin` and no `PrielRefreshView`. In presets 0, 2, 3 and 6
it finds the widgets of the preset table in `demo.md` and no other. It then flips each switch of
Preferences and walks again. Stock presets stay stock, and now a test says so.

`mouse drag` (core or display suite, one test per widget): the property defaults to FALSE; a mouse
drag with the primary button, injected, moves nothing and claims nothing while it is FALSE; with
TRUE it moves the content as a touch does (swipe bin: offset follows, release decides; refresh
view: a pull past 72 px refreshes); touch works with either value; the property notifies only on
change.

`demo touches` runs in preset 0. It injects a tap, a horizontal flick, a pull past 72 px and a
long press on a row. The tap pushes the message page and the other three push nothing.

`screenshot.sh` runs under `dev/headless-run`; no shot comes from the real desktop. `all` writes
`home.png` and the six files it wrote before. The German screenshot named in `demo.md` shows
German strings. No text is clipped at 200 %.
