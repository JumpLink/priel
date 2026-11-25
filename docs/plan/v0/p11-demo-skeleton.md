# P11 — Demo skeleton, gettext, German catalogue, metainfo

Status: done 2026-11-25
Executor: `paid-sonnet` · Needs: P00, P10 · Unblocks: P12, P14, P18, P21

**Goal.** `eu.jumplink.PrielDemo` exists as `docs/design/demo.md` describes it, translatable from
its first string, with six empty scenes that later phases fill.

**Read first:** `docs/design/demo.md` — it decides the shell, sizes, names and strings. Anything
it does not decide is a gap: stop and report (README rule 1).

## Files

`demo/main.c`, `demo/priel-demo-window.{c,h}`, `demo/*.ui` (GtkBuilder XML, as libadwaita; no
Blueprint dependency), `demo/scenes/` with one empty page per scene,
`demo/eu.jumplink.PrielDemo.desktop.in`, `demo/eu.jumplink.PrielDemo.metainfo.xml.in`,
`demo/eu.jumplink.PrielDemo.json` (Flatpak, runtime 51, Priel as a module,
`--talk-name=org.sigxcpu.Feedback`), `po/POTFILES.in`, `po/LINGUAS`, `po/de.po`,
`po/meson.build`, `dev/screenshot.sh`, `dev/check-potfiles.sh`.

## Content

- gettext domain `priel`, initialised by the library. English msgids, `de.po` complete in the
  same commit.
- Command-line switches that make every later gate scriptable: `--scene=<id>`, `--state=<name>`,
  `--quit-after=<s>`, `--text-scale=<n>`, `--reduced-motion`, `--no-animations`. They set
  `GtkSettings` in-process (the headless session has no dconf).
- `dev/screenshot.sh <scene|all> <out>` drives `dev/headless-run --window-shot` with those
  switches.
- `dev/check-potfiles.sh`: every source with a translatable string is in `POTFILES.in`.

## Gate

```bash
./dev/gates.sh
./dev/check-potfiles.sh
msgfmt --check --statistics po/de.po -o /dev/null 2>&1 | grep -qvE 'fuzzy|untranslated'  # fails on either word
appstreamcli validate --no-net build/demo/eu.jumplink.PrielDemo.metainfo.xml
desktop-file-validate build/demo/eu.jumplink.PrielDemo.desktop
./dev/headless-run -- build/demo/priel-demo --quit-after=2                               # exit 0, stderr empty
LANG=de_DE.UTF-8 ./dev/headless-run --size 360x740 -- ./dev/screenshot.sh home /tmp/de.png
flatpak-builder --force-clean /tmp/priel-fb demo/eu.jumplink.PrielDemo.json              # required in CI
```

Open `/tmp/de.png` and one English shot: the window matches the shell in `demo.md`, every string
in the German shot is German.
