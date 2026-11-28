# P70 — The demo's list, with Priel or with libspongy, side by side

Status: open
Executor: `paid-sonnet` · Needs: P67 · Unblocks: P71, P66

**Goal.** Pascal, 2026-11-28, on the 6T: the VibeOS apps (Material look) feel much smoother than
anything in the Priel demo. Almost every VibeOS app scrolls with libspongy's `SpongyScrollView`
(`projects/vibeos/libspongy/`, MIT, pulpoff). After this phase, the demo's message list can run on
either engine, switchable at runtime and from the command line, so that Pascal feels the
difference with the same rows under the same finger, and the probe measures both.

**Not in the library.** libspongy goes into the demo only. `src/` and `behaviour/` do not change,
`libpriel-0.so` gains no symbol, and nothing links against the installed
`libspongy-gtk-1.so` (VibeOS ships no headers or `.pc`).

## What to build

1. **Vendor** `spongy.c`, `spongy.h`, `spongy-gtk.c`, `spongy-gtk.h` unchanged from the werkstatt
   checkout `projects/vibeos/libspongy/` (record its commit) into `demo/third-party/spongy/`, with
   pulpoff's copyright and MIT in `REUSE.toml` (`SPDX-FileCopyrightText: 2026 pulpoff`) and a
   short `README.md` there: source, commit, why it is here, that it is never shipped in the library.
   Prefix nothing and patch nothing; if it does not build against GTK 4.24, report it.
2. **Engine switch.** `--engine=priel|spongy|gtk` in `demo/main.c` (default `priel`), and the same
   three as an `AdwComboRow` "Scroll engine" in the demo's preferences, applied at once to the
   message list. `gtk` is a stock `GtkScrolledWindow`, the lower reference. `--scroll-view` stays
   as an alias for `--engine=priel`.
3. **Same rows, same everything.** Only the scroll container changes. The refresh view, the swipe
   rows and the context menus stay as they are and must still work on each engine; a feature that
   cannot work in Spongy (say, the refresh pull) is listed in the README and the report, not worked
   around.
4. **Probe.** `--probe` records which engine ran (a column or the file name), so
   `bench/analyse.py` compares runs.
5. **Device.** Three launchers in the brief's report, not in the repo: the demo on each engine.
   The orchestrator installs them.

## Gate

```bash
./dev/gates.sh
./dev/variants.sh all -- ./dev/gates.sh a11y visual
for e in priel spongy gtk; do
  ./dev/headless-run --size 360x740 -- build/demo/priel-demo --engine=$e --self-test || exit 1; done
./dev/check-symbols.sh && ./dev/girs-check.sh
uvx reuse lint
```

Plus an `nm -D --defined-only` diff of `libpriel-0.so` against main that is empty, and a replay of
`bench/traces/vertical-scroll.trace` on each engine with `frame_interval` p50/p95 in the report.
