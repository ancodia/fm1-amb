#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Charles Vestal
# Copyright (C) 2026 dregan.dev
# web/editor/params.json: the settings' table made from the code (tests/host/amb_test.c --json), for the editor's simulated device and the
# tests. The real device sends the same table over SysEx; this keeps the file from drifting. Run from anywhere.
set -e
cd "$(dirname "$0")/.."
out=app/build/tests
mkdir -p "$out"
cc -std=gnu99 -O1 -Iapp/dsp -Ibase/include -DEN_HOST -o "$out/amb_map" tests/host/amb_test.c app/dsp/amb.c -lm
"$out/amb_map" --json > web/editor/params.json
echo "web/editor/params.json: $(grep -c '"i"' web/editor/params.json) settings"
