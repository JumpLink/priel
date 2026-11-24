#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# girs-check.sh [BUILDDIR]
#
# Installs into a temporary prefix, runs ts-for-gir on Priel-0.gir and fails when the output is
# missing or mentions a type it could not resolve.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
B=${1:-build}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
meson install -C "$B" --destdir "$tmp/root" >/dev/null
gir=$(find "$tmp/root" -name Priel-0.gir | head -n1)
[ -n "$gir" ] || { echo "girs-check: Priel-0.gir was not installed" >&2; exit 1; }
log="$tmp/ts-for-gir.log"
ts-for-gir generate Priel-0 -g "$(dirname "$gir")" -g /usr/share/gir-1.0 -o "$tmp/out" \
  --ignoreVersionConflicts >"$log" 2>&1 || { cat "$log" >&2; exit 1; }
[ -f "$tmp/out/priel-0.d.ts" ] || { echo "girs-check: no priel-0.d.ts generated" >&2; exit 1; }
if grep -iE 'unresolved|unknown type|cannot (find|resolve)|ERROR' "$log" | grep -i priel >&2; then
  echo "girs-check: unresolved type in Priel-0" >&2; exit 1
fi
if grep -nE 'unresolved|: any /\*' "$tmp/out/priel-0.d.ts" >&2; then
  echo "girs-check: unresolved type in priel-0.d.ts" >&2; exit 1
fi
