#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The editor's GitHub Pages site: web/editor, and the firmware in the browser (./build.sh --web, needs emcc) under emu/.
# The editor's "Try without a device" starts that emulator beside it and talks to it as to an FM-1 plugged in
# (the emulator's "port" part, a BroadcastChannel on the same origin). Never into web/editor itself: the CLAP plug-in embeds that.
#   tools/build_pages.sh [OUT]       (default app/build/editor-site; PYTHON for ./build.sh)
set -e
cd "$(dirname "$0")/.."
OUT="${1:-app/build/editor-site}"
sh build.sh --web
rm -rf "$OUT"
mkdir -p "$OUT/emu"
cp -R web/editor/. "$OUT/"
cp -R app/build/emu/. "$OUT/emu/"
[ -f "$OUT/emu/parts/port_client.js" ] || { echo "build_pages: the emulator has no port part (app/fm1.toml emu)"; exit 1; }
echo "pages: $OUT ($(du -sk "$OUT" | cut -f1) kB)"
