# P09 — GIR, typelib, pkg-config, docs, GJS smoke test

Status: done 2026-11-24
Executor: `paid-sonnet` · Needs: P00 · Unblocks: P14, P18, P21

**Goal.** A GJS app can `import Priel from "gi://Priel?version=0"` and `ts-for-gir` can generate
`@girs/priel-0`. Doing it before there is a widget keeps the introspection surface honest.

## Files

`src/meson.build` (`gnome.generate_gir`, `gnome.generate_vapi`, `pkg.generate`),
`doc/priel.toml.in`, `doc/urlmap.js`, `doc/meson.build` (libadwaita's `doc/` is the model),
`tests/smoke.js`, `dev/girs-check.sh`, `dev/check-symbols.sh`.

## Content

- Namespace `Priel`, nsversion `0`, symbol prefix `priel`, identifier prefix `Priel`, includes
  `Gtk-4.0` and `Adw-1`. pkg-config `priel-0`, requires `gtk4` and `libadwaita-1`.
- gi-docgen with libadwaita's annotation conventions and `--fatal-warnings`. Each widget page
  will carry a "CSS nodes" section in libadwaita's wording, documented because apps need it and
  explicitly **not** promised stable.
- `dev/check-symbols.sh` (after libadwaita's `.gitlab-ci/api-visibility.sh`): every exported
  symbol starts with `priel_` and appears in the GIR; nothing from `behaviour/` is exported.
- `dev/girs-check.sh`: installs into a temporary prefix, runs `ts-for-gir` on `Priel-0.gir`, and
  fails on an unresolved type.
- No `PRIEL_AVAILABLE_IN_*` promise yet: version 0 is not frozen before P08.

## Gate

```bash
meson setup build --reconfigure -Dintrospection=enabled -Ddocumentation=true --prefix=$PWD/build/prefix
meson compile -C build 2>&1 | tee build/compile.log
! grep -E 'Priel-0\.gir.*[Ww]arning|src/.*: Warning: Priel' build/compile.log   # scanner silent
meson install -C build >/dev/null
./dev/check-symbols.sh                                   # exit 0
! grep -c 'Ebb' build/src/Priel-0.gir                    # no behaviour type in the GIR
./dev/girs-check.sh                                      # exit 0
GI_TYPELIB_PATH=build/prefix/lib64/girepository-1.0 LD_LIBRARY_PATH=build/prefix/lib64 \
  gjs -m tests/smoke.js                                  # prints "Priel 0.0.1"
./dev/gates.sh introspection
```

A scanner warning is a broken annotation and becomes a wrong TypeScript type downstream; it is a
failure, not noise.
