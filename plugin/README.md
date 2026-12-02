# KHARAYO CLAP plug-in (Linux)

Every setting of the FM-1 as a parameter (automation; the knobs follow the panel), and the web editor
(`web/editor`) as its window, over the FM-1's second USB MIDI port ("MIDI 2": needs firmware with two
cables, so a DAW can hold the first).

    git submodule update --init plugin/third_party/clap plugin/third_party/choc
    cmake -S plugin -B plugin/build -DCMAKE_BUILD_TYPE=Release && cmake --build plugin/build
    mkdir -p ~/.clap && cp plugin/build/KHARAYO.clap ~/.clap/

Needs: node, python3, gtk3, webkit2gtk-4.1, alsa. The editor and the settings table are embedded at build time
(`tools/gen_params.mjs`, `tools/embed.py`), so rebuild after `sh tools/gen_editor_params.sh` or an editor change.

Try it without a DAW:

    plugin/build/link_test                                # the line to an ALSA stand-in for the FM-1
    plugin/build/host_smoke plugin/build/KHARAYO.clap       # parameters, automation, state
    KHARAYO_DEBUG=1 plugin/build/host_smoke plugin/build/KHARAYO.clap --gui   # its window for 6 s on an X window of its own
    clap-validator validate plugin/build/KHARAYO.clap

How it works: `src/link.cpp` (ALSA sequencer, a thread, a lock file so one plug-in has the port), `src/plugin.cpp` (parameters,
state, the window as a GtkPlug in the host's X11 window holding a choc WebView; `window.khSend` / `khRecv` / `khSet` are the
bridge the editor's `Native` device uses). The plug-in reads the settings itself (HELLO, GET) and learns the editor's SETs and the
panel's CC/NRPN echoes, so Bitwig's parameters stay in step.

The FM-1's own setup (the Global group: Tune, MIDI, Audio out, **USB audio**, the MIDI in ports, Autoplay, Visual, Deep pages ...) is not a
parameter: the host can't see or automate it, a project's state doesn't restore it, and the plug-in never sends it. Changing USB
audio makes the FM-1 leave the USB bus and come back, which drops Bitwig's audio device; change it on the FM-1 or in the web
editor. `KHARAYO_DEBUG=1` logs every setting the plug-in sends (and from where) to `$XDG_RUNTIME_DIR/kharayo-plugin.log`.
