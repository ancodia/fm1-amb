# AMB-1 CLAP plug-in (Linux)

Every setting of the FM-1 as a parameter (automation; the knobs follow the panel), and the web editor
(`web/editor`) as its window, over the FM-1's second USB MIDI port ("MIDI 2": needs firmware with two
cables, so a DAW can hold the first).

    git submodule update --init plugin/third_party/clap plugin/third_party/choc
    cmake -S plugin -B plugin/build -DCMAKE_BUILD_TYPE=Release && cmake --build plugin/build
    mkdir -p ~/.clap && cp plugin/build/AMB-1.clap ~/.clap/

Needs: node, python3, gtk3, webkit2gtk-4.1, alsa. The editor and the settings table are embedded at build time
(`tools/gen_params.mjs`, `tools/embed.py`), so rebuild after `sh tools/gen_editor_params.sh` or an editor change.

Try it without a DAW:

    plugin/build/link_test                                # the line to an ALSA stand-in for the FM-1
    plugin/build/host_smoke plugin/build/AMB-1.clap       # parameters, automation, state
    AMB1_DEBUG=1 plugin/build/host_smoke plugin/build/AMB-1.clap --gui   # its window for 6 s on an X window of its own
    clap-validator validate plugin/build/AMB-1.clap

How it works: `src/link.cpp` (ALSA sequencer, a thread, a lock file so one plug-in has the port), `src/plugin.cpp` (parameters,
state, the window as a GtkPlug in the host's X11 window holding a choc WebView; `window.ambSend` / `ambRecv` / `ambSet` are the
bridge the editor's `Native` device uses). The plug-in reads the settings itself (HELLO, GET) and learns the editor's SETs and the
panel's CC/NRPN echoes, so Bitwig's parameters stay in step.
