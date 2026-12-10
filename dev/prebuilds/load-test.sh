#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# load-test.sh <prebuild-dir> <version>
#
# The real load test of a staged prebuild, on the OS that runs it: dlopen(RTLD_NOW) of the library,
# then `gi://Priel` under that OS's own gjs. Only the search path of the test itself points at the
# directory; nothing of the build tree is on it.
set -euo pipefail

dir=$(cd "${1:?prebuild directory}" && pwd)
expected=${2:?expected version}
here=$(cd "$(dirname "$0")" && pwd)

case "$(uname -s)" in
  Linux)  lib=libpriel-0.so.0;    pathvar=LD_LIBRARY_PATH ;;
  Darwin) lib=libpriel-0.0.dylib; pathvar=DYLD_LIBRARY_PATH ;;
  *) echo "load-test: unsupported OS $(uname -s)" >&2; exit 1 ;;
esac

python3 -I -c '
import ctypes, os, sys
ctypes.CDLL(sys.argv[1], mode=os.RTLD_NOW)
print("dlopen(RTLD_NOW) ok:", sys.argv[1])
' "$dir/$lib"

got=$(env GI_TYPELIB_PATH="$dir" "$pathvar=$dir" gjs -m "$here/load-test.js")
echo "$got"
[ "$got" = "Priel $expected" ] || { echo "load-test: expected 'Priel $expected'" >&2; exit 1; }
