#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# meson.build's version (argv[2]) is the spec's Version and the top debian/changelog entry's. A dry-run package build
# (Open-Mixer/.github's build-deb.yml off a tag) writes <version>+git<n>.<sha> into the changelog it builds from: the
# part from + on is the build's, not the source's.
set -eu
root=$1 want=$2
spec=$(sed -n 's/^Version:[[:space:]]*//p' "$root/packaging/rme-control.spec")
deb=$(sed -n '1s/^rme-control (\([^)+-]*\).*/\1/p' "$root/debian/changelog")
[ "$spec" = "$want" ] || { echo "version-agree: the spec says $spec, meson.build $want" >&2; exit 1; }
[ "$deb" = "$want" ] || { echo "version-agree: debian/changelog says $deb, meson.build $want" >&2; exit 1; }
