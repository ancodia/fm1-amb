# KHARAYO roadmap

Branch `kharayo`. Everything under "Done" is built and tested on the host (`sh tests/run_tests.sh`, `./build.sh`); "Not tried" means it has not run on a real FM-1, in Bitwig or in a browser build yet.

## Done
- **KHARAYO, a fork of AMB-1.** New name, ids, storage tags, file format and words (see `docs/NAMES-AND-MENUS.md` for old to new). A clean break: AMB-1's saved patches and `.amb1.json` files are not read.
- **Menus in three depths.** A layer's button opens Play (four knobs to turn while it runs), then Shape, then Deep; SELECT goes round a depth, SEL goes down and twice up; each layer remembers its page at each depth; `Deep pages` (Setup, Menus) leaves Deep out of the FM-1's menus. The Shape and Deep pages are made from the editor's cards (`tools/gen_menu.mjs`: every card has a `depth`), so the two are one list. Rest chance became each layer's Skip, FX is a page like the others and Glitch became FX's Stutter. Not tried on the FM-1.
- **Start-up screen**: the mandala with the name and `[tagline]` (`app_splash`). Not tried on the FM-1.
- **Fast editor open**: HELLO ends with a hash of the settings table, so the editor (and the plug-in) skip the 349 INFO requests when it matches the bundled `params.json` or a copy kept from an earlier open.
- **Plug-in**: the FM-1's own setup (the Global group, USB audio among it) is not a host parameter and is never sent; `KHARAYO_DEBUG=1` logs what it sends. Not tried in Bitwig: check `journalctl -kf` for a USB disconnect when the window opens.
- **Bass**: louder (gain, a soft clip that gives small speakers something to hear, Sub 30 and Harmonic 30 on new patches). Check by ear.
- **The mandala and the dregan.dev look**: the screen, the web editor, the CLAP plug-in and the Android app share a deep-purple ground, a peach accent and a slowly evolving mandala behind everything; the `Visual` setting (Moving, Still, Off). Screenshots of all of it come from `tools/gen_screenshots.sh`. The screen redraw costs about a tenth of the CPU while it moves: read `plat_render_peak_us` on Setup. Not tried on the FM-1.
- **Remote control**: CC, NRPN and SysEx over USB MIDI, the web editor (layers, cards, mixer), docs in `docs/REMOTE.md`. Tried on the FM-1: the first version.
- **Drum kit**: six tracks, each a machine (kick, snare, metal, FM, tone, noise) with its own sound settings; generated or fixed patterns (1-16 steps a track, accents); six starting kits; a step-grid editor; Hits 0 plays the fixed patterns, above it the generated ones; SEL makes new patterns (the editor's New pattern, SysEx `REGEN`); a **voice library** (the eight patches' voices for the pad, lead, bass and drum tracks, SysEx `VOICES` / `VOICE`); on the kit pages the white keys are a step sequencer. Not tried on the FM-1 (CPU with six tracks is unmeasured).
- **Step locks, bass patterns, Autoplay**: hold a step key for its own machine, pitch, level, chance and sound settings (per patch, saved, undoable); the bass can be a drone, arp, pattern or pulse with jitter; Autoplay at power-up. SysEx protocol 5 (`LOCKS`, `LOCKSET`). Tested in the simulator only.
- **USB stems**: the USB audio input can carry 11 dry channels (pad L R, lead L R, bass, six drum tracks; the `USB audio` setting, which makes the FM-1 enumerate again); the editor records them as a file each. Not tried on the FM-1: enumeration, 1,012-byte packets, CPU, and how many channels each browser gives.
- **MIDI clock in, notes in, a second USB MIDI port, the CLAP plug-in (`plugin/`), the Stutter settings, undo and redo, clear patch, patch names, mutes and solos, your own sounds, the scope.** Not tried on the FM-1 or in Bitwig, apart from the plug-in loading and showing its window.
- **Audio out**: `Audio out` setting (speaker + USB, or USB only); the editor's Listen and Record over the FM-1's USB audio.

## Next
1. **Replace the placeholders**: `[tagline]`, `[one-line description]`, the intro paragraphs and credits in the README and manual, and the names PATCH1 to PATCH8 and KIT1 to KIT6.
2. **Rename the repository** to `ancodia/kharayo` (the links, the words URL and the Pages site point at it) and publish a new words file for the screen reader.
3. **Play from the DAW**: each layer (pad, lead, bass, kit) gets a source: generated, MIDI, or both. Open question: the pad's channel-1 notes toggle the scale today; proposed: move that to the control channel when the pad is on MIDI or both.
4. **Custom sounds and their menus**: a sound designer in the editor for any layer's voice, and the choice of which settings each page shows. The panel reads its menu through `view_layer` / `view_depth` / `menu_*` (`app/ui.c`), so a flash object written by the editor can replace the const table (a page's `cont` flag, which makes a second page of a card, is data too); the SysEx for it, and the flash format, are not designed yet.
5. **The editor shows a dropped part** (Song, Arrange) dimmed.

## Unmeasured
CPU headroom on hardware, DAW CC lanes on channel 16, the emulator and web app builds (no `emcc` in the development environment: they build in the workflows).
