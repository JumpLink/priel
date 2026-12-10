#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# girs-package.sh TS_FOR_GIR_VERSION OUTDIR [BUILDDIR]
#
# Builds the npm package @girs/priel-0 from the installed Priel-0.gir. The package version is the
# ts-for-gir version, as for every @girs package, and its @girs dependencies ask for the same one:
# pick the version the consuming app already pins for @girs/gtk-4.0, or the app gets two copies of
# the GTK types. Publishing is a separate step: `npm publish --access public OUTDIR/priel-0`.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
[ $# -ge 2 ] || { echo "usage: $0 TS_FOR_GIR_VERSION OUTDIR [BUILDDIR]" >&2; exit 2; }
V=$1 OUT=$2 B=${3:-build}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
meson install -C "$B" --destdir "$tmp/root" >/dev/null
gir=$(find "$tmp/root" -name Priel-0.gir | head -n1)
[ -n "$gir" ] || { echo "girs-package: Priel-0.gir was not installed" >&2; exit 1; }
npx -y "@ts-for-gir/cli@$V" generate Priel-0 -g "$(dirname "$gir")" -g /usr/share/gir-1.0 \
  -o "$OUT" --package --ignoreVersionConflicts >"$tmp/log" 2>&1 || { cat "$tmp/log" >&2; exit 1; }
pkg="$OUT/priel-0/package.json"
[ -f "$pkg" ] || { echo "girs-package: no $pkg" >&2; exit 1; }
# The generator points every package at gjsify/types, which holds only GNOME's libraries.
node -e '
  const fs = require("fs"), p = process.argv[1], j = JSON.parse(fs.readFileSync(p, "utf8"));
  j.repository = { type: "git", url: "git+https://github.com/atoll-os/priel.git" };
  j.bugs = { url: "https://github.com/atoll-os/priel/issues" };
  j.homepage = "https://github.com/atoll-os/priel#readme";
  fs.writeFileSync(p, JSON.stringify(j, null, 2) + "\n");
' "$pkg"
grep -q "\"version\": \"$V\"" "$pkg" || { echo "girs-package: version is not $V" >&2; exit 1; }
echo "$OUT/priel-0"
