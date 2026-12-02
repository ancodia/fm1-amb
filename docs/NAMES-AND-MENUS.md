# From AMB-1 to KHARAYO: what became what

A record of the rename and of the menu rework (branch `kharayo`). The choices are the author's ("Kharayo naming map"). The product name is written **KHARAYO**, all caps, wherever a person reads it; machine ids are lowercase.

It was a **clean break**. AMB-1's saved patches on the FM-1 (the storage tags changed), `.amb1.json` files (the file key changed) and the CLAP plug-in's saved state (its tag changed) are not read. A new FM-1 install starts from the eight factory patches.

## Identity

| AMB-1 | KHARAYO |
|---|---|
| AMB-1 (screen, editor, docs, WAV tags) | KHARAYO |
| build `AMB`, `amb.bin`, `amb.fwsc`; hub id `amb` | `kharayo`, `kharayo.bin`, `kharayo.fwsc`; hub id `kharayo` |
| USB `AMB-1` / `AMB-1 FM-1` (the editor finds the device by name: `listen.js`, `device.js`, Android `Link.kt`) | `KHARAYO` / `KHARAYO FM-1` |
| CLAP `dev.ancodia.amb1`, `AMB-1.clap`, state tag `AMB1`, `amb1://editor`, `AMB1_DEBUG` | `dev.ancodia.kharayo`, `KHARAYO.clap`, `KHRY`, `kharayo://editor`, `KHARAYO_DEBUG` |
| Android `org.amb1.editor`, `Theme.Amb` | `dev.ancodia.kharayo`, `Theme.Kharayo` |
| piece file `{amb1:1}`, `.amb1.json`, "Not an AMB-1 piece." | `{kharayo:1}`, `.kharayo.json`, "Not a KHARAYO patch." |
| flash magics `ENO1` / `AMK1` / `AML1` | `KHR1` / `KHK1` / `KHL1` |
| JS bridge `ambSend` `ambRecv` `ambSet` `AmbNative` `AmbAudio` `ambOpened` | `khSend` `khRecv` `khSet` `KhNative` `KhAudio` `khOpened` |
| localStorage `amb1.listenInput`, `amb1.table.*`, `eno-app-1`; service-worker cache `amb-editor-v2` | `kharayo.listenInput`, `kharayo.table.*`, `kharayo-app-1`; `kharayo-editor-v1` |
| `charlesvestal.github.io/fm1-amb/`, `github.com/charlesvestal/fm1-amb` | `ancodia.github.io/kharayo/`, `github.com/ancodia/kharayo` |
| tagline and descriptions | `[tagline]`, `[one-line description]` (placeholders) |

Kept: the `en_` prefix and the file names `amb.c` / `amb.h` / `amb_test.c` (internal), the engine's `P_*` setting names in code, `V_BELLS` / `P_BELLS` (internal), the credits to fm1-base, fm1-reader, FoMni-1 and Felucca (real upstreams, with their own URLs), and the package/author fields in `firmware.json` and `fm1.toml` (the author is still Charles Vestal there until you change it).

## Words

| AMB-1 | KHARAYO |
|---|---|
| garden (`V_GARDEN`, `sp_garden`, screen-garden.png) | universe (`V_UNIVERSE`, `sp_universe`, screen-universe.png) |
| growing / resting (PLAY) | RUNNING / STOPPED |
| freeze / thaw (REC), "held" | HOLD ON / HOLD OFF, "held" |
| piece, recipe | patch, init (PATCH1 to PATCH8: Garden, Departures, Voices, Afternoon, Night Bus, Shoreline, Glass, Tides) |
| kits Soft pulse, Deep and dry, Glass percussion, Tonal mallets, Dusty clap, Minimal | KIT1 to KIT6 |
| pool | pitch set; the root is the **key** |
| bells (layer, settings `Bell …`, `Bells in`, `Mute bells`, `Stutter bells`) | Lead (`Lead …`, `Lead in`, `Mute lead`, `Stutter lead`) |
| Pulse (setting 3, `Mute pulse`, `V_PULSE`) | Drums (`Drums`, `Mute drums`, `V_DRUMS`) |
| loops (`Loop1 pan` …) | lanes (`Lane1 pan` …) |
| Humanize | Jitter |
| Rest chance (`Bass rest`, `Loop rest`, `Drum rest`) | each layer's Skip (`Bass skip`, `Lead skip`, `Drum skip`) |
| Arc time / Swell cycle | Period (Song, Deep, Entry) |
| Bass wander | Bass walk (Walk) |
| Drum vary / Variation | Drum mutate (Mutate) |
| Backdrop | Visual |
| Drop-outs, Drop length / random / layers / drums | Dropout, Dropout length / random / layers / drums (page: Arrange) |
| Glitch (editor layer, FX page) | Stutter, under FX in both |
| choir / Voices (pad type) | Formant |
| Rhodes / E-piano (pad type, page, settings `Rhodes …`) | FM keys (`FM keys …`) |
| MIDI in: Guide | Follow |
| Drum mode: Generated / Drawn, "Custom" at Hits 0 | Generated / Fixed |
| Bell tone ("Tone" / "Damping"), Pad tone ("Colour" / "Type") | Damping, Type (both sides) |
| Build-up / Build, Velocity step / Step, Strike / Strike index | Build, Vel step, Strk idx (fixes the Bell voice knob that said "Strike" and set the strike index) |
| NOT SAVED FLASH ERROR | SAVE FAILED |
| THE ROOT STAYS (SETUP), stale | THE KEY STAYS (SONG) |

Settings are stored and sent by index, so renaming them did not move the protocol; `params.json`, the HELLO hash and `docs/REMOTE.md` were regenerated. Old editor files are refused rather than mapped.

## Menus

Every layer has the same three depths: **Play** is one page of four knobs to turn while it runs, **Shape** is the sound of the layer and how its line is built, **Deep** is engine detail set once.

| Layer | Play | Shape | Deep |
|---|---|---|---|
| Song | Tempo, Density, Evolve, Drift | Harmony (Key, Scale, Motion), Weights (2), Arrange (2) | Entry (Fade in, Delay, Stagger, Period) |
| Pad | Level, Bright, Swell, Type | Sound (Voice, Cutoff), Envelope, Width | FM keys, Formant (2), Vowels |
| Lead | Level, Damping, Decay, Skip | Sound (Voice, Octave, FM index, Idx decay), Strike, Jitter | Lane pan / pitch / index / decay / ratio, Op 3, Ratios (2) |
| Bass | Level, Cutoff, Walk, Skip | Sequence, Arp, Rhythm (2), Sound, Filter, Envelope | Osc 1 (2), Osc 2 (2), Feel |
| Drums | Level, Hits, Mutate, Skip | Kit, Groove, Step locks | Pattern, Sound, Sound 2, Mix, Track FX (+ the hidden Step pages) |
| FX | Delay, Reverb, Size, Drive | Delay, Reverb (2), Stutter (2) | Tape, Echo, Auto stutter (2) |
| Setup | Tune, Ctl ch, Speaker, Lights | MIDI, MIDI in, Menus | Audio & start |

How you move: a layer's button opens its Play page from anywhere and, pressed again on the layer, steps Play → Shape → Deep → Play; SELECT goes round the pages of a depth (on Play, from layer to layer); SEL goes down a depth and twice goes up; SEL + OCT steps through every page; SEL + a drum key opens that track's Kit page. Each layer remembers its last page at each depth. The header reads `LAYER - DEPTH n/N`.

Where it differs from the proposal:

- **Pad's fourth Play knob is Type** (there is no Pad skip setting); Pad's Sound page is Voice and Cutoff, and its Envelope page keeps all four envelope settings (the editor draws the envelope from them).
- **Lead's Play knobs are Level, Damping, Decay, Skip**: the proposal said "Density", but Density belongs to Song and there is no per-lead density setting. Octave is on the Sound page (OCT− / OCT+ still move it from any page).
- **Period sits on Entry** (its fourth knob) instead of a page of its own.
- **Bass:** Octave is on Sound, and the main tone's Level, Sub and Harmonic are on Osc 1 (two pages), so every bass setting has a page.
- **Drums:** Kit comes before Groove in the ring (the hand-made pages come first); Groove has Swing, Hat tone and Choke, and Lock source and Variety have their own page (Step locks).
- **Deep pages** (new global setting 348, on by default) is on Setup's **Shape** page "Menus", not in Deep, so you can always get back to it. It is hidden from the plug-in like the rest of the FM-1's setup.
- **Layer button, repeat tap:** a second tap used to do nothing; it now takes the depth step.
- **Editor layer ids** are `song pad lead bass drums fx setup`; the Glitch layer is gone (FX has the Stutter cards), and a layer shows Play, Shape, then Deep in a fold.
- **Start-up screen** (asked for during the work): the mandala across the screen with the name and `[tagline]`.

## Still to decide

- The placeholders: `[tagline]`, `[one-line description]`, `[what it is: intro paragraph]`, `[credits: …]`, and the names PATCH1 to PATCH8 and KIT1 to KIT6.
- The repository name (`ancodia/kharayo`) and the author fields.
