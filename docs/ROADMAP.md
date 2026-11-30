# AMB-1 roadmap

Branch `remote-control`. Everything in "Done" is built and tested on the host; "Tried on the FM-1" notes what has run on real hardware.

## Done
- **Remote control**: CC, NRPN and SysEx over USB MIDI, the web editor (layers, cards, mixer), docs in `docs/REMOTE.md`. Tried on the FM-1: the first version.
- **Dark screen, per-layer mutes, editor redesign.** Not yet tried on the FM-1.
- **Drum kit**: six tracks, each a machine (kick, snare, metal, FM, tone, noise) with its own sound settings; generated or drawn patterns (1-16 steps a track, accents); six starting kits; a step-grid editor. Not yet tried on the FM-1 (CPU with six tracks is unmeasured).
- **Drums from the panel and the editor**: Hits 0 plays the drawn patterns, above it the generated ones; SEL makes new patterns (the editor's New pattern, SysEx `REGEN`); Vary makes the generated patterns live bar by bar; Kit and Drum pages (SEL + OCT); a **voice library** (the eight pieces' voices for the pad, bells, bass and drum tracks, from the panel and the editor, SysEx `VOICES` / `VOICE`); each piece starts with a kit of its own; SEL + a top-row key opens a layer's pages or a drum track, EDIT + the key mutes it; on the Kit and Drum pages the white keys are a step sequencer for the selected track (lit keys, a running playhead). The editor has undo and redo, and tags its recordings. Not yet tried on the FM-1; the editor's UI is untried in a browser.
- **USB stems**: the USB audio input can carry 11 dry channels (pad L R, bells L R, bass, six drum tracks; the `USB audio` setting, which makes the FM-1 enumerate again); the editor records them as a file each. Reverb and echo are shared, so a stem has none (a full-speed packet holds 11 channels of 16 bit; an FX return would need a second endpoint). Not yet tried on the FM-1: enumeration, 1,012-byte packets, CPU, and how many channels each browser gives.
- **MIDI clock in, notes in, a second USB MIDI port, the CLAP plug-in (`plugin/`), the Glitch layer** (stutter settings), the editor shell and the renamed controls. Not yet tried on the FM-1 or in Bitwig, apart from the plug-in loading and showing its window.
- **Menus and the panel's editing**: the pages are a tree (SELECT along a level, SEL into the page's menu, SEL twice back up); FX held 2 s for new drum patterns; the drum tracks on the first six black keys (SEL opens, EDIT mutes), EDIT + ENV / ARP / LFO / SEQ mutes a layer; **undo and redo** (EDIT + F3 / G3); **clear a piece** (SAVE held, then SAVE to confirm; the reset to the recipe is gone); **piece names** (SysEx `NAME`, saved with the kit object, renamed in the editor). The menus are made from the editor's cards (`tools/gen_menu.mjs`), each setting on one page (checked by `menu_audit.amb`); FX is a list of its effects (Glitch is the last). A **scope** of the selected layer, track or mix runs behind the screen (`en_scope`). Not yet tried on the FM-1.
- **Audio out**: `Audio out` setting (speaker + USB, or USB only); the editor's Listen and Record over the FM-1's USB audio.

## Next
1. **Play from the DAW**: each layer (pad, bells, bass, kit) gets a source: generated, MIDI, or both. Open question: the pad's channel-1 notes toggle the scale today; proposed: move that to the control channel when the pad is on MIDI or both.
2. **Plugin** (CLAP/VST3): a controller made from `web/editor/params.json` and the layout, sending CC/NRPN, recalling a piece by SysEx.

3. **Custom sounds and their menus**: a sound designer in the editor for any layer's voice (not only the stock engines), and the choice of which settings each menu page shows. The panel already reads its menu through `menu_parent` / `menu_child` / `menu_sibling` / `menu_knob` (`app/ui.c`), so a flash object written by the editor can replace the const table (a page's `cont` flag, which makes a second page of a card one row of a list, is data too); the SysEx for it, and the flash format, are not designed yet.

## Unmeasured
CPU headroom on hardware, DAW CC lanes on channel 16, WASM builds (no `emcc` here).
