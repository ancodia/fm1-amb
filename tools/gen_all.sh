#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Charles Vestal
# Copyright (C) 2026 dregan.dev
# Every file made from the settings' table (app/dsp/amb.c PARAMS) and the editor's cards (web/editor/layout.js), in the order they depend on each other:
#   web/editor/params.json   the table, as the editor and the tests read it        (gen_editor_params.sh)
#   app/menu.gen.h           the device's menu pages, from the cards and the table (gen_menu.mjs)
#   docs/REMOTE.md           the CC map and the table in the remote-control doc     (gen_remote_doc.sh)
#   tools/gen_all.sh            make them all
#   tools/gen_all.sh --check    make nothing: fail if one is not what the code gives (tests/run_tests.sh runs this)
set -e
cd "$(dirname "$0")/.."
OUTS="web/editor/params.json app/menu.gen.h docs/REMOTE.md"
if [ "${1:-}" = "--check" ]; then
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' EXIT
    for f in $OUTS; do mkdir -p "$tmp/$(dirname "$f")"; cp "$f" "$tmp/$f"; done
    sh tools/gen_editor_params.sh >/dev/null
    node tools/gen_menu.mjs >/dev/null
    sh tools/gen_remote_doc.sh >/dev/null
    bad=0
    for f in $OUTS; do
        if ! cmp -s "$f" "$tmp/$f"; then echo "gen_all: $f is not what the code gives (tools/gen_all.sh)"; bad=1; fi
        cp "$tmp/$f" "$f"                         # (a check changes nothing)
    done
    [ $bad -eq 0 ] && echo "generated files up to date"
    exit $bad
fi
sh tools/gen_editor_params.sh
node tools/gen_menu.mjs
sh tools/gen_remote_doc.sh
