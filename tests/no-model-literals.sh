#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# A model is a declaration, not code (docs/design.md section 3): no source file
# names a model, an element or a scale figure. Usage: no-model-literals.sh <src dir>
# The search is proved able to find one first: a planted literal must be found.
set -eu
src=$1
pattern='Babyface|Fireface|UCX|UFX|Playback Volume|Main-Out|32768|65536'
probe=$(mktemp)
trap 'rm -f "$probe"' EXIT
printf 'const char *x = "Main-Out AN1";\n' >"$probe"
if ! grep -E -q "$pattern" "$probe"; then
	echo "no-model-literals: the search cannot find a planted literal" >&2
	exit 1
fi
if grep -E -n "$pattern" "$src"/*.c "$src"/*.h; then
	echo "no-model-literals: a source file names a model or an element; it belongs in data/models/" >&2
	exit 1
fi
