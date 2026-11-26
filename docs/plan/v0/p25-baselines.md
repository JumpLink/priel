# P25 — Baseline runs R and A, tolerances frozen

Status: open
Executor: **Pascal** (the phone, the camera, the Android side) · Needs: P12 (P24 dropped) · Unblocks: P29

**Goal.** Configuration R (Android on the 6T) and A (stock GNOME mobile with what apps write by
hand today) measured, and **the tolerances frozen** before the first Priel number exists.
Concept §3.1: changing them later is a new experiment.

## Steps

1. **R.** P24 is dropped, so R uses existing LineageOS apps whose lists swipe, refresh and open a
   long-press menu, by hand on the camera. Name each app and version in the log. Frame statistics
   and decision agreement are "not measurable, because no reference app" for R.
2. **A.** Curlew as it ships today on stock GNOME mobile or Phosh: its hand-wired long-press,
   right-click and keyboard menus, and its plain conversation list. Curlew has no swipe row, so
   the swipe scene uses the TypeScript `SwipeRow` from `@gjsify/adwaita-extended` in the same
   list; say in the log that this row comes from a second app.
3. Touch to photon with the 240 fps camera, 20 repetitions per scene.
4. Write `docs/results/tolerances.md` and mark it frozen with the date.

The 6T switches systems slowly (werkstatt `docs/workstation/oneplus-vibeos.md`, trap 11): do R
in one session and A in another, not back to back.

## Gate

```bash
grep -cE '^\| .* \| R \|' docs/results/*.md            # ≥ 1
grep -cE '^\| .* \| A \|' docs/results/*.md            # ≥ 1
grep -c '^Frozen: ' docs/results/tolerances.md         # 1
```

Each row has all seven metrics or an explicit "not measurable, because …", and a subjective
rating per scene kept apart from the numbers. Failed attempts stay in the log.
