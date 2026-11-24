#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# variants.sh <light|dark|hc|hc-dark|all> -- <cmd> [args...]
#
# Runs the command once per variant with PRIEL_VARIANT exported and `%s` in its arguments replaced
# by the variant's name. It starts no compositor: dev/headless-run reads PRIEL_VARIANT. RTL, large
# text, reduced motion and animations off are set in-process by the tests.
set -euo pipefail

usage() { echo "usage: variants.sh <light|dark|hc|hc-dark|all> -- <cmd> [args...]" >&2; exit 2; }
[ $# -ge 3 ] && [ "$2" = -- ] || usage

case "$1" in
  all) variants=(light dark hc hc-dark) ;;
  light|dark|hc|hc-dark) variants=("$1") ;;
  *) usage ;;
esac
shift 2

status=0
for v in "${variants[@]}"; do
  args=("${@//%s/$v}")
  echo "variants: $v" >&2
  PRIEL_VARIANT="$v" "${args[@]}" || status=$?
done
exit "$status"
