#!/bin/sh
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# Build the Debian packages of the checkout in $PWD and lint them. Meant for a debian:sid
# container (CI and release run it on amd64 and arm64); the .debs land in $1 (default: ../out).
set -eu

out="${1:-$PWD/../out}"
export DEBIAN_FRONTEND=noninteractive

apt-get update
apt-get install -y --no-install-recommends \
  build-essential devscripts equivs lintian fakeroot ca-certificates
mk-build-deps -i -r -t "apt-get -y --no-install-recommends" debian/control
rm -f priel-build-deps_*.deb

dpkg-buildpackage -us -uc -b
mkdir -p "$out"
cp ../*.deb ../*.changes "$out"/
lintian --fail-on error,warning --display-info "$out"/*.changes
