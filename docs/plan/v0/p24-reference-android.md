# P24 — The reference Android app

Status: dropped (Pascal, recorded 2026-11-26): no purpose-built app. P25 measures R with the camera on
existing Android apps and gives up frame statistics and decision agreement for R
Executor: `paid-sonnet` · Needs: P03 · Unblocks: P25

**Goal.** A subject for configuration R. The concept compares against "platform stock list,
swipe to dismiss, pull to refresh" on LineageOS, measured with `dumpsys gfxinfo <package>` and
replayed traces — which needs a package that shows exactly the six measured presets (`--scene` 1 to 6) and reports its
commit and cancel decisions. No stock LineageOS app does.

**Decision for Pascal before this starts:** build this small app, or measure existing apps with
the camera only and give up frame statistics and decision agreement for R. Record the answer in
`docs/decisions/0003-reference-app.md`.

## Files

`bench/reference-android/` — a minimal Kotlin app, MIT, platform and AndroidX widgets with their
default behaviour and no custom motion: `RecyclerView` with 1,000 rows, `ItemTouchHelper` swipe
to dismiss, `SwipeRefreshLayout`, fragment navigation with predictive back, a modal bottom sheet,
a long-press popup menu. `bench/reference-android/replay.sh` turns a `.trace` into touch events
through `adb`. The app logs each decision to logcat in the format `bench/replay` prints.

This is the reference platform's own design language, kept in `bench/`. Nothing of it enters
`src/`, `behaviour/` or the demo.

## Gate

```bash
grep -c '^Status: build' docs/decisions/0003-reference-app.md        # 1
( cd bench/reference-android && ./gradlew --quiet assembleDebug )
../../scripts/android_emulator.sh start <avd>          # werkstatt's wrapper; never a bare `emulator`
adb install -r bench/reference-android/app/build/outputs/apk/debug/app-debug.apk
bench/reference-android/replay.sh bench/traces/flick.trace | grep -cE '^decision (commit|cancel)$'   # 1
adb shell dumpsys gfxinfo eu.jumplink.priel.reference framestats | grep -c '^---PROFILEDATA---'      # ≥ 1
```

Whether `framestats` also produces data on LineageOS on the 6T stays unverified until P25.
