#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gates.sh [--builddir DIR] [suite...]
#
# No suite: every commit gate, in order. With suites (core, display, a11y, visual, introspection,
# bench): configure, build and run just those. display, a11y and visual run under dev/headless-run.
# A skipped test is a failure. CI runs this same script.
set -euo pipefail

cd "$(dirname "$(readlink -f "$0")")/.."
BUILD=build
if [ "${1:-}" = --builddir ]; then BUILD="${2:?--builddir needs a directory}"; shift 2; fi
SUITES=("$@")

setup_args=(-Dintrospection=enabled -Ddocumentation=true -Dtests=true -Dexamples=true)
if [ -f "$BUILD/build.ninja" ]; then
  meson setup --reconfigure "$BUILD" "${setup_args[@]}"
else
  meson setup "$BUILD" "${setup_args[@]}"
fi
meson compile -C "$BUILD"

run_suites() { # run_suites <headless|plain> suite...
  local mode=$1; shift
  local args=() have=0 s out
  for s in "$@"; do
    if [ -n "$(meson test -C "$BUILD" --list --suite "$s" 2>/dev/null)" ]; then
      args+=(--suite "$s"); have=1
    else
      echo "gates: suite '$s' has no tests yet" >&2
    fi
  done
  [ "$have" = 1 ] || return 0
  out=$(mktemp)
  if [ "$mode" = headless ]; then
    ./dev/headless-run -- meson test -C "$BUILD" "${args[@]}" --print-errorlogs 2>&1 | tee "$out"
  else
    meson test -C "$BUILD" "${args[@]}" --print-errorlogs 2>&1 | tee "$out"
  fi
  local rc=${PIPESTATUS[0]}
  if grep -qE '^Skipped:[[:space:]]+[1-9]' "$out"; then
    echo "gates: a skipped test is a failure" >&2; rc=1
  fi
  rm -f "$out"
  return "$rc"
}

if [ ${#SUITES[@]} -eq 0 ]; then
  run_suites plain core
  run_suites headless display a11y visual
  node dev/prebuilds/generate-platform-packages.mjs --check
  uvx reuse lint
  clang-format --dry-run --Werror $(git ls-files -co --exclude-standard '*.c' '*.h')
  msgfmt --check --statistics po/de.po -o /dev/null
else
  plain=() headless=()
  for s in "${SUITES[@]}"; do
    case "$s" in
      display|a11y|visual) headless+=("$s") ;;
      *) plain+=("$s") ;;
    esac
  done
  [ ${#plain[@]} -eq 0 ] || run_suites plain "${plain[@]}"
  [ ${#headless[@]} -eq 0 ] || run_suites headless "${headless[@]}"
fi
