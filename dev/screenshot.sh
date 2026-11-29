#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# screenshot.sh <scene|all|list> <out> [demo switches...]
#
# One demo window with its shadow on a transparent ground, via headless-run --window-shot on a
# monitor of 2560x1720 at scale 2 (docs/design/demo.md, Screenshots). The script owns its monitor,
# so it works from inside another headless-run session too. <scene> is a name or number from the
# list below; `all` writes <out>/<name>.png, `list` the metainfo shots (`contacts` is the contacts screen) into <out>. PRIEL_BUILD picks the build directory (default build).
# Extra switches (--state, --size, --text-scale, ...) go to priel-demo. LANG decides the language.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
BUILD=${PRIEL_BUILD:-build}
[ $# -ge 2 ] || { sed -n '5,11p' "$0" | sed 's/^# \{0,1\}//' >&2; exit 2; }
WHAT=$1 OUT=$2; shift 2

scene_number() {
  case "$1" in
    scene-[0-6]) echo "${1#scene-}" ;;
    home|0) echo 0 ;;
    swipe-actions|2) echo 2 ;;
    pull-to-refresh|3) echo 3 ;;
    context-menu|6) echo 6 ;;
    long-list|1) echo 1 ;;
    back-swipe|4) echo 4 ;;
    bottom-sheet|5) echo 5 ;;
    contacts|messages|chat) echo "$1" ;;
    *) echo "screenshot: unknown scene '$1'" >&2; return 1 ;;
  esac
}

shot() { # shot <scene> <out.png> [switches...]
  local n out=$2; n=$(scene_number "$1"); shift 2
  local scene=(--scene="$n")
  case "$n" in
    contacts|chat) scene=() ;;
    messages) scene=(--app=messages) ;;
  esac
  PRIEL_LOCALEDIR="$PWD/$BUILD/po" \
    ./dev/headless-run --size 2560x1720 --scale 2 --window-shot "$out" -- \
    "$BUILD/demo/priel-demo" "${scene[@]}" "$@"
}

if [ "$WHAT" = list ]; then
  # The metainfo set of docs/design/demo.md, Screenshots: preset 0, default settings.
  mkdir -p "$OUT"
  export LANGUAGE=en
  shot contacts "$OUT/1-contacts.png" --size=360x700 "$@"
  LANGUAGE=de shot contacts "$OUT/1-contacts.de.png" --size=360x700 "$@"
  shot contacts "$OUT/2-selection.png" --state=selecting --size=360x700 "$@"
  PRIEL_VARIANT=dark shot contacts "$OUT/3-context-menu.png" --state=menu-open --size=360x700 "$@"
  shot contacts "$OUT/4-detail.png" --state=detail --size=360x700 "$@"
  shot contacts "$OUT/5-clock.png" --app=clock --size=360x700 "$@"
  shot contacts "$OUT/6-settings.png" --app=settings --size=360x700 "$@"
  shot messages "$OUT/7-messages.png" --size=360x700 "$@"
  shot contacts "$OUT/8-photos.png" --app=photos --size=360x700 "$@"
elif [ "$WHAT" = all ]; then
  mkdir -p "$OUT"
  for s in home long-list swipe-actions pull-to-refresh back-swipe bottom-sheet context-menu; do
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
