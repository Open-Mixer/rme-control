#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# The package, installed in a clean Fedora or Debian container that holds nothing else:
#
#   tests/package-check.sh <directory holding the .rpm or .deb files>
#
# installs rme-control with what it pulls in, then checks the installed application: every shared library it
# links resolves, it answers --help without a display, its model declarations and capability catalog, desktop file, metainfo and manual
# page are where the build put them, and the desktop file and metainfo validate.
set -eu
dir=$(cd "$1" && pwd)
if command -v dnf >/dev/null 2>&1; then
	set --
	for p in "$dir"/rme-control-[0-9]*.rpm; do
		case $p in *.src.rpm) ;; *) set -- "$@" "$p" ;; esac
	done
	[ $# -gt 0 ] || { echo "FAIL: no rme-control binary RPM in $dir"; exit 1; }
	dnf install -y -q --setopt=install_weak_deps=False desktop-file-utils appstream "$@"
	rpm -q rme-control
else
	export DEBIAN_FRONTEND=noninteractive
	apt-get update -qq
	apt-get install -y -qq --no-install-recommends desktop-file-utils appstream \
		"$dir"/rme-control_*.deb
	dpkg -l rme-control | tail -n 1
fi

fail() { echo "FAIL: $*"; exit 1; }
bin=/usr/bin/rme-control
[ -x "$bin" ] || fail "$bin is not installed"
if ldd "$bin" | grep 'not found'; then fail "a library $bin links does not resolve"; fi
ldd "$bin" | grep -q 'libadwaita-1\.so' || fail "$bin does not link libadwaita"
"$bin" --help | grep -q -e '--help' || fail "$bin --help printed no usage"
[ -s /usr/share/rme-control/models/babyface-pro.json ] || fail "the Babyface Pro declaration is not installed"
[ -s /usr/share/rme-control/capabilities/babyface-pro.json ] || fail "the Babyface Pro capability catalog is not installed"
[ -s /usr/share/wireplumber/wireplumber.conf.d/50-rme-control-babyface-pro.conf ] || fail "the Babyface Pro WirePlumber drop-in is not installed"
grep -q "omx.caps" /usr/share/wireplumber/wireplumber.conf.d/50-rme-control-babyface-pro.conf || fail "the WirePlumber drop-in sets no omx.caps"
desktop-file-validate /usr/share/applications/org.openmixer.RmeControl.desktop
appstreamcli validate --no-net /usr/share/metainfo/org.openmixer.RmeControl.metainfo.xml
# the container images leave documentation out on install (dnf tsflags=nodocs, dpkg path-exclude): the package file's
# own contents say whether it ships the manual page
if command -v dnf >/dev/null 2>&1; then files=$(rpm -qlp "$@"); else files=$(dpkg-deb -c "$dir"/rme-control_*.deb); fi
echo "$files" | grep -q '/usr/share/man/man1/rme-control\.1' || fail "the package ships no manual page"
echo "package-check: ok"
