# AMB-1 roadmap

Branch `remote-control`. Everything in "Done" is built and tested on the host; "Tried on the FM-1" notes what has run on real hardware.

## Done
- **Remote control**: CC, NRPN and SysEx over USB MIDI, the web editor (layers, cards, mixer), docs in `docs/REMOTE.md`. Tried on the FM-1: the first version.
- **Dark screen, per-layer mutes, editor redesign.** Not yet tried on the FM-1.
- **Drum kit**: six tracks, each a machine (kick, snare, metal, FM, tone, noise) with its own sound settings; generated or drawn patterns (1-16 steps a track, accents); six starting kits; a step-grid editor. Not yet tried on the FM-1 (CPU with six tracks is unmeasured).
- **Audio out**: `Audio out` setting (speaker + USB, or USB only); the editor's Listen and Record over the FM-1's USB audio.

## Next
1. **Play from the DAW**: each layer (pad, bells, bass, kit) gets a source: generated, MIDI, or both. Open question: the pad's channel-1 notes toggle the scale today; proposed: move that to the control channel when the pad is on MIDI or both.
2. **Plugin** (CLAP/VST3): a controller made from `web/editor/params.json` and the layout, sending CC/NRPN, recalling a piece by SysEx.

## Unmeasured
CPU headroom on hardware, DAW CC lanes on channel 16, WASM builds (no `emcc` here).
