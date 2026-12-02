#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The screenshots of the docs, made from the code (nothing is drawn by hand):
#   the FM-1's screen   from the simulator's scenarios (tests/scenarios, `shot FILE.png`; app/build/host/kharayo_host: ./build.sh --host)
#   the editor          headless Chromium on web/editor with ?sim (the simulated device), at a desktop and a phone size
# The CLAP plug-in and the Android app show this same editor in a web view (plugin/src, android/app): their pages are the files the
# editor shot is of; what is theirs alone (the host's window, Android's bars) is checked by hand.
#   tools/gen_screenshots.sh [--device | --editor]      (default: both; PYTHON for ./build.sh --host, CHROMIUM for the browser)
set -e
cd "$(dirname "$0")/.."
what="${1:-all}"
S=app/build/scenarios
HOST=app/build/host/kharayo_host
if [ "$what" != "--editor" ]; then
    [ -x "$HOST" ] || sh build.sh --host
    for s in first help motion pieces backdrop menu splash; do
        mkdir -p "$S/$s"
        "$HOST" "tests/scenarios/$s.amb" "$S/$s" >/dev/null
    done
    rm -f docs/img/screen-*.png
    cp "$S/first/universe.png" docs/img/screen-universe.png
    for n in pad lead bass drums fx setup; do cp "$S/first/$n.png" "docs/img/screen-$n.png"; done
    cp "$S/motion/hold.png" docs/img/screen-hold.png
    cp "$S/pieces/formant.png" docs/img/screen-formant.png
    cp "$S/menu/shape.png" docs/img/screen-shape.png
    cp "$S/menu/deep.png" docs/img/screen-deep.png
    cp "$S/splash/splash.png" docs/img/screen-splash.png
    cp "$S/help/help_save.png" docs/img/screen-help.png
    cp "$S/help/fx_turning.png" docs/img/screen-turning.png
    cp "$S/backdrop/backdrop_off.png" docs/img/screen-backdrop-off.png
    echo "docs/img/screen-*.png: the FM-1's screen"
fi
if [ "$what" != "--device" ]; then
    B="${CHROMIUM:-$(command -v chromium || command -v chromium-browser || command -v google-chrome-stable || true)}"
    [ -n "$B" ] || { echo "no Chromium (CHROMIUM=/path/to/it)"; exit 1; }
    prof=$(mktemp -d)
    shot() {   # name width height query
        "$B" --headless=new --no-sandbox --disable-gpu --allow-file-access-from-files --user-data-dir="$prof" \
            --window-size="$2,$3" --virtual-time-budget=4000 --screenshot="docs/img/editor-$1.png" \
            "file://$PWD/web/editor/index.html?sim&$4" >/dev/null 2>&1
    }
    rm -f docs/img/editor-*.png
    shot pad 1200 700 layer=pad
    shot pad-deep 1200 900 layer=pad\&deep
    shot fx 1200 700 layer=fx
    shot drums 1200 700 layer=drums
    shot setup 1200 700 layer=setup
    shot phone 390 780 layer=pad
    rm -rf "$prof"
    echo "docs/img/editor-*.png: the editor (the web page, and the CLAP plug-in's and the Android app's)"
fi
