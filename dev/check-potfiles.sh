#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# check-potfiles.sh: every source with a translatable string is listed in po/POTFILES.in.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
rc=0
while IFS= read -r f; do
  grep -qxF "$f" po/POTFILES.in || { echo "check-potfiles: $f has translatable strings but is not in po/POTFILES.in" >&2; rc=1; }
done < <(git ls-files -co --exclude-standard 'src/*.c' 'behaviour/*.c' 'demo/*.c' 'demo/**/*.c' 'demo/*.ui' 'demo/**/*.ui' 'demo/*.in' |
  xargs grep -lE '(\b_|\bN_|\bC_|\bNC_|\bQ_)[[:space:]]*\(|translatable="yes"|^(Name|Comment|Keywords)=|<(name|summary|p|keyword|caption)>' 2>/dev/null |
  sort -u | grep -v '^demo/.*gresource')
exit $rc
