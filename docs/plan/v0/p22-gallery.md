# P22 — The six scenes and the screenshots

Status: open
Executor: `paid-sonnet` · Needs: P14, P18, P21 (or a no-go from P19) · Unblocks: P23

**Goal.** The demo is complete as `docs/design/demo.md` describes it, and its screenshots are
taken by one command.

**Read first:** `docs/design/demo.md` — scenes, content, sizes, the screenshot list and the
captions. Nothing here is yours to choose.

## Files

`demo/scenes/*.c` and `*.ui` (the fictional data set in `demo/data/` already landed with P11),
`demo/eu.jumplink.PrielDemo.metainfo.xml.in` (screenshots and captions), `po/` (new strings,
German complete), `dev/screenshot.sh` (the list from `demo.md`), `docs/screenshots/`.

## Content

- Scene 1 a 1,000-row `GtkListView`, scene 4 `AdwNavigationView` push and swipe back, scene 5
  `AdwBottomSheet`: **stock widgets only** — they measure the platform. Scenes 2, 3 and 6 use
  Priel. After a no-go in P19, scene 3 says in one sentence why it is empty and still exists,
  so the platform numbers keep their slot.
- Every gesture in the demo has its keyboard and menu path.
- Each scene takes `--state=` for every state the reviews and the screenshots need.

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
! grep -rnE 'priel_|Priel' demo/scenes/scene-1* demo/scenes/scene-4* demo/scenes/scene-5*   # stock scenes stay stock
```

`screenshot.sh` runs under `dev/headless-run`; no shot comes from the real desktop. The German
screenshot named in `demo.md` shows German strings. No text is clipped at 200 %.
