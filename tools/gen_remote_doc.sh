#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Charles Vestal
# Copyright (C) 2026 dregan.dev
# docs/REMOTE.md: its text (docs/REMOTE.head.md) and the settings' table, made from the code (tests/host/amb_test.c --map),
# so the CC map cannot drift from the firmware. Run from anywhere; rewrites docs/REMOTE.md.
set -e
cd "$(dirname "$0")/.."
out=app/build/tests
mkdir -p "$out"
cc -std=gnu99 -O1 -Iapp/dsp -Ibase/include -DEN_HOST -o "$out/amb_map" tests/host/amb_test.c app/dsp/amb.c -lm
{ cat docs/REMOTE.head.md; echo; "$out/amb_map" --map; } > docs/REMOTE.md
echo "docs/REMOTE.md: $(grep -c '^| [0-9]' docs/REMOTE.md) settings"
