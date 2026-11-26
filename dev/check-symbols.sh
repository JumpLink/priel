#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# check-symbols.sh [BUILDDIR]
#
# Every symbol libpriel exports starts with priel_ and appears in the GIR; nothing from
# behaviour/ (ebb_) is exported. Modelled on libadwaita's .gitlab-ci/api-visibility.sh.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
B=${1:-build}
lib=$(ls "$B"/src/libpriel-*.so.*.*.* | head -n1)
gir="$B/src/Priel-0.gir"
rc=0
syms=$(nm -D --defined-only "$lib" | awk '$2 ~ /^[TDBRVW]$/ {print $3}' | grep -vE '^(_init|_fini|_edata|_end|__bss_start)$' || true)
[ -n "$syms" ] || { echo "check-symbols: no exported symbols in $lib" >&2; exit 1; }
for s in $syms; do
  case "$s" in
    priel_*) grep -q -e "c:identifier=\"$s\"" -e "glib:get-type=\"$s\"" "$gir" || { echo "check-symbols: $s is not in the GIR" >&2; rc=1; } ;;
    *) echo "check-symbols: unexpected export: $s" >&2; rc=1 ;;
  esac
done
exit "$rc"
