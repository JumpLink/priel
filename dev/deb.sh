#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# deb.sh [out-dir]
#
# Builds one Debian package, priel-demo, with the library and the demo app, on the machine it runs
# on (so on the phone for arm64). For trying the demo, not for a distribution archive: the library
# ships inside the demo's package until it has an API to promise. Needs meson, a compiler, the
# GTK 4 / libadwaita headers, dpkg-deb, dpkg-shlibdeps and fakeroot. Writes
# <out-dir>/priel-demo_<version>_<arch>.deb (default: build-deb/).
set -euo pipefail

src=$(cd "$(dirname "$0")/.." && pwd)
out=${1:-$src/build-deb}
build=$out/build
stage=$out/stage
arch=$(dpkg --print-architecture)
ver=$(sed -nE "s/^ *version: *'([^']+)'.*/\1/p" "$src/meson.build" | head -1)
# PRIEL_REV names the commit when the tree was copied without its .git (a build on the phone).
rev=${PRIEL_REV:-$(git -C "$src" rev-parse --short HEAD 2>/dev/null || echo unknown)}
version="$ver~git$rev"

rm -rf "$build" "$stage"
mkdir -p "$out"
meson setup "$build" "$src" --prefix=/usr --buildtype=release \
  -Dtests=false -Dexamples=true -Ddocumentation=false -Dintrospection=disabled -Dvapi=disabled
meson compile -C "$build"
DESTDIR="$stage" meson install -C "$build" --no-rebuild

libdir=$(find "$stage/usr/lib" -name 'libpriel-*.so.*' -printf '%h\n' | head -1)
# The headers and the .pc file are for building against Priel, not for the demo.
rm -rf "$stage/usr/include" "$libdir/pkgconfig" "$libdir"/libpriel-*.so

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/debian"
printf 'Source: priel\n\nPackage: priel-demo\nArchitecture: any\n' >"$work/debian/control"
deps=$(cd "$work" && dpkg-shlibdeps -O --ignore-missing-info -l"$libdir" \
  "$stage/usr/bin/priel-demo" "$libdir"/libpriel-*.so.* 2>/dev/null | sed -n 's/^shlibs:Depends=//p')
size=$(du -sk "$stage" | cut -f1)

mkdir -p "$stage/DEBIAN" "$stage/usr/share/doc/priel-demo"
cp "$src/LICENSES"/*.txt "$stage/usr/share/doc/priel-demo/"
cat >"$stage/DEBIAN/control" <<EOF
Package: priel-demo
Version: $version
Architecture: $arch
Maintainer: Pascal Garber <pascal@jumplink.eu>
Installed-Size: $size
Depends: $deps
Section: x11
Priority: optional
Homepage: https://github.com/atoll-os/priel
Description: Touch-first widgets on GTK 4 and libadwaita (demo)
 Priel Demo is a small suite of phone apps (Photos, Clock, Messages,
 Settings, Contacts) built with Priel, a library of touch-first widgets
 that extends libadwaita and follows the GNOME HIG. The package carries
 the library itself as well.
EOF
echo 'activate-noawait ldconfig' >"$stage/DEBIAN/triggers"

deb="$out/priel-demo_${version}_$arch.deb"
fakeroot dpkg-deb --build --root-owner-group "$stage" "$deb" >/dev/null
echo "$deb"
