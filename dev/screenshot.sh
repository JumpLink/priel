#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# screenshot.sh <scene|all> <out> [demo switches...]
#
# One demo window with its shadow on a transparent ground, via headless-run --window-shot on a
# monitor of 2560x1720 at scale 2 (docs/design/demo.md, Screenshots). The script owns its monitor,
# so it works from inside another headless-run session too. <scene> is a name or number from the
# list below; `all` writes <out>/<name>.png. PRIEL_BUILD picks the build directory (default build).
# Extra switches (--state, --size, --text-scale, ...) go to priel-demo. LANG decides the language.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
BUILD=${PRIEL_BUILD:-build}
[ $# -ge 2 ] || { sed -n '5,11p' "$0" | sed 's/^# \{0,1\}//' >&2; exit 2; }
WHAT=$1 OUT=$2; shift 2

scene_number() {
  case "$1" in
    scene-[1-6]) echo "${1#scene-}" ;;
    home|swipe-actions|2) echo 2 ;;
    pull-to-refresh|3) echo 3 ;;
    context-menu|6) echo 6 ;;
    long-list|1) echo 1 ;;
    back-swipe|4) echo 4 ;;
    bottom-sheet|5) echo 5 ;;
    *) echo "screenshot: unknown scene '$1'" >&2; return 1 ;;
  esac
}

shot() { # shot <scene> <out.png> [switches...]
  local n out=$2; n=$(scene_number "$1"); shift 2
  PRIEL_LOCALEDIR="$PWD/$BUILD/po" \
    ./dev/headless-run --size 2560x1720 --scale 2 --window-shot "$out" -- \
    "$BUILD/demo/priel-demo" --scene="$n" "$@"
}

if [ "$WHAT" = all ]; then
  mkdir -p "$OUT"
  for s in long-list swipe-actions pull-to-refresh back-swipe bottom-sheet context-menu; do
    shot "$s" "$OUT/$s.png" "$@"
  done
else
  # A directory (or a path ending in /) gets <scene>.png, as `all` does.
  case "$OUT" in
    */) mkdir -p "$OUT"; OUT="$OUT$WHAT.png" ;;
    *) if [ -d "$OUT" ]; then OUT="$OUT/$WHAT.png"; fi ;;
  esac
  shot "$WHAT" "$OUT" "$@"
fi
