# AMB-1 names and menus: a map

Reference for the rebrand and the menu redesign. Made from the code on 2026-12-01; line numbers drift.
## 1. Brand and identity strings

| String | Where | Breaks if renamed? |
|---|---|---|
| `AMB-1` (product) | `app/app.h:10` APP_NAME, `app/fm1.toml:4-5`, `firmware.json`, README, MANUAL, BUILDING | display |
| `AMB` build name and `amb.bin` / `amb.fwsc` | `app/fm1.toml:2`, `.github/workflows/release.yml` | package file names |
| `"id": "amb"` | `firmware.json:3` | Firmware Hub identity |
| USB `AMB-1` / `AMB-1 FM-1` | `app/fm1.toml:4-5` | the editor finds the device by name: `listen.js:7`, `device.js:156`, Android `Link.kt:98` regexes |
| tagline "A generative ambient machine for the FM-1", "inspired by Brian Eno's Music for Airports" | fm1.toml, firmware.json, `tools/make_pages.py`, README, MANUAL, `web/app/index.html`, comments in `amb.c` and `amb.h` | display |
| `web/app` title "A generative ambient garden", footer "Ambient 1: Music for Airports" | `web/app/index.html:9-10, 69-70, 106` | display |
| editor title, h1 and manifest "AMB-1 editor" | `web/editor/index.html:5,11`, `manifest.webmanifest` | display |
| piece file `{amb1:1,…}`, `.amb1.json`, "Not an AMB-1 piece." | `web/editor/editor.js:431-444` | **file format** |
| WAV tags `AMB-1` / `AMB-1 editor`, file prefix | `editor.js:470-513` | export metadata |
| "Simulated AMB-1", "That is not an AMB-1.", "Is it the AMB-1 firmware?" | `device.js:9,132,168,174` | display |
| localStorage `amb1.listenInput`, `eno-app-1` | `editor.js:499`, `web/app/index.html:116` | resets the user's saved choice |
| SW cache `amb-editor-v2` | `sw.js:3` | internal |
| CLAP `dev.ancodia.amb1`, `AMB-1.clap`, state tag `AMB1` | `plugin/src/plugin.cpp:26-27, 288` | **DAW sessions** |
| `amb1://editor`, `AMB1_DEBUG`, `AMB1_PAGE` | plugin.cpp | internal |
| Android `org.amb1.editor`, `Theme.Amb`, label "AMB-1 editor" | `android/app/build.gradle.kts`, manifest | **app updates** (the id) |
| JS bridge `ambSend/ambRecv/ambSet/AmbNative/AmbAudio/ambOpened/…` | plugin, android, `device.js`, `listen.js` | rename all at once |
| kit flash magic `0x314B4D41` ("AMK1") | `app/app.h:77` | **orphans stored kits** |
| `en_` / `EN_` engine prefix | `amb.h`, `amb.c` | code only |
| words URL `charlesvestal.github.io/fm1-amb/words/` | `app/words.tsv:4` | devices in the wild point at the old files: keep them |
| owner mismatch: `ancodia` (plugin id, `.gitmodules`) vs `charlesvestal` (everything else) | | decide before rebranding |
| credits (Eno, Dattorro, Felucca, fm1-base, fm1-reader, Groove OS, M-VAVE, dregan.dev mandala) | README, MANUAL | not AMB's own: keep as credits |

## 2. The metaphor vocabulary
**garden, grow/growing, rest/resting, freeze/thaw, piece, recipe, pool, tend, breath/breathe, swell, arc, tide, drift, wander, evolve, motion, bells, loops (Music for Airports tape loops), pulse, space, glitch, guide, backdrop/mandala, drop-outs, strike, choir, voices**

**Screen messages** (`app/ui.c`):
- RESTING / GROWING (PLAY)
- FREEZE ON/OFF (REC)
- NEXT CHORD ON THE BAR (EDIT)
- CLEARED ‹piece›, CLEAR PIECE? EDIT: YES, NOT CLEARED
- SAVED, NOT SAVED FLASH ERROR
- THE ROOT STAYS (SETUP): stale, since Root is on Song now
- 3 NOTES AT LEAST
- NEW PATTERN, CUSTOM PATTERNS
- BELL OCTAVE
- UPDATE MODE IN 3.. / CANCELLED
- PAD/BELLS/BASS/DRUMS MUTED/ON/SOLO/ALL ON, TRACK N
- RESET ‹piece›
- UNDO/REDO N CHANGES
- "held" (top-right while frozen)

**Help cards** (`ui.c:2042-2054`):
- THE SONG: TEMPO, EVOLVE, MOTION, DRIFT
- THE PAD: LEVEL, SWELL, BRIGHT, COLOUR
- THE BELLS: LEVEL, DENSITY, TONE, OCTAVE
- THE BASS: LEVEL, OCTAVE, GLIDE, FIFTH
- THE DRUMS: LEVEL, HITS (0: DRAWN), SWING, VARY
- THE FX: DELAY, DELAY TIME, REVERB, SIZE
- SETUP: ROOT, TUNE, SPEAKER, LIGHTS
- THE NEXT CHORD, ON THE BAR
- FREEZE: THE CHORD HOLDS / AND THE REVERB RINGS ON / AGAIN: THAW
- SAVES ALL EIGHT PIECES / KEEP HOLDING: CLEAR THE PIECE

Several of these cards are stale: they don't match the knobs the pages have now.

**Knob hints** (`ui.c:98-115`): COPIES A PIECE'S PAD SOUND IN, …BELLS IN, …BASS IN, HOW LONG THE BELLS DECAY, 0 PLAYS YOUR DRAWN PATTERNS, HOW MUCH PATTERNS MOVE.

**Screen reader** (`sp_garden`, `sp_piece_text`, `ui.c:2658-2711`): "Chord", ", frozen", ", next chord", ". Drums resting", ", growing" / ", resting", "PIECE …". The words table is `app/words.tsv`. Its keys must match the screen text exactly, and a changed line means a new words file (the old ones stay published).

**Editor copy** (`layout.js` layer blurbs and card help):
- "how the piece unfolds", "The slow chords.", "Notes that ring and fade."
- "How slowly the piece wanders", "Each chord breathes in and out."
- "Four loops of different lengths", "The chance a note strays"
- "The bells re-strike their last note"
- buttons: "Piece on the device", "Save/Load/Clear piece", "Try without a device"

**Manual** (`docs/MANUAL.md`):
- the intro ("breathing voices… tend it… let it grow")
- §5 "The garden"
- "The first piece, Garden"
- Freeze, Rest, thaw, "blooms", tide, "sparse and full", "Each piece is a recipe for the whole garden"
- the Music-for-Airports loop refs ("1/1", "2/1", "2/2")
- Guide ("the notes steer the garden")
- the Names section (`:684-687`), which already maps the old names to the current ones
- image files `screen-garden.png`, `screen-frozen.png`, `screen-turning.png`: these are referenced from fm1.toml, firmware.json, README and `gen_screenshots.sh`

**Code identifiers** that carry the old names: `V_GARDEN`, `V_PULSE`, `V_SPACE`, `sp_garden`, and the editor layer ids `song`, `pulse`, `space`, `glitch`, `device`.

## 3. Named content

**Pieces** (`amb.c:115-126` PIECES; the manual table is at `MANUAL.md:217-226`). Each piece has a default kit (`PIECE_KIT`, `amb.c:131`):

| # | Piece | Key and scale | Tempo | Default kit |
|---|---|---|---|---|
| 0 | Garden | D Dorian | 72 | Soft pulse |
| 1 | Departures | C# Ionian | 60 | Minimal |
| 2 | Voices | F Aeolian | 56 | Minimal |
| 3 | Afternoon | G Lydian | 84 | Deep and dry |
| 4 | Night Bus | A Aeolian | 96 | Dusty clap |
| 5 | Shoreline | E pent. major | 64 | Glass percussion |
| 6 | Glass | Eb pent. minor | 76 | Glass percussion |
| 7 | Tides | Bb Mixolydian | 70 | Tonal mallets |

Recipe names aren't stored on the device; only names the user typed are. So renaming changes only pieces the user hasn't named.

**Kits** (`web/editor/kit.js:106-140`, plus `tools/gen_kits.mjs` → `app/dsp/kits.h`): Soft pulse ("The original…"), Deep and dry, Glass percussion, Tonal mallets, Dusty clap, Minimal. Each has a blurb.

**Voice library labels** (`app/voices.c:173`, `library.js`) are built as machine + piece, e.g. "Kick - Night Bus", "Metal 2 - Garden". They change by themselves when the pieces are renamed.

**Value labels** (`amb.c` ~201-256):
- Pad type: Rhodes / Voices
- Bass mode: Drone / Arp / **Pattern** / **Pulse**
- MIDI in: Off / Play / **Guide**
- Drum mode: **Generated / Drawn**, shown as "Custom" when Hits is 0
- Backdrop: Moving / Still / Off
- Lock follow: Steps / Hits
- Stutter drums: All / None
- Echo time: device "1/4." "1/2." vs editor "Dotted quarter" "Dotted half"
- Scale names: device "Mixolyd." "Pent maj" vs editor "Mixolydian" "Major pentatonic"

**Drum-machine labels** (`ui.c:43-50` MACH_LABEL). These are AMB's own: Body, Tuning, Bend, Click, Reson, Bursts, N pitch, N tone, 2nd harm, 3rd harm.

## 4. Themed setting names (PARAMS table, `amb.c`)

Settings are stored and sent **by index**, so renaming them doesn't break device saves or the protocol. Editor piece files **do** key on the name (`settings: {name: value}`), so a rename needs an alias table in `editor.js` Load.

| Idx | Table name | Editor label | Device label |
|---|---|---|---|
| 3 | Pulse | Level (Drums) | Level |
| 5 / 6 / 15 | Evolve / Drift / Motion | same | same |
| 13 | Swell | Swell | Swell |
| 14 | Bell tone | Damping | Tone |
| 21 | Bell oct | Octave | Octave |
| 22 | Pad tone | Type | Colour |
| 54-62 | Bell idx, idx+, fade, fade+, ring, tilt, Strike, Strike+, Bell 8ve | FM index, Strike index, Index decay, Index decay +, Decay, Decay tilt, Attack, Attack +, Octave chance | Bell voice's 4th knob is "Strike" but sets Bell idx+ (a mislabel) |
| 63 | Humanize | Timing | Timing |
| 64-83 | Loop1-4 pan/reg/idx/dec/rat | Loops table | Loop pan/pitch/index/decay/ratio pages |
| 89-92 | Pad rise / hang / fall / breath | Attack / Hold / Release / Length | same |
| 113 / 114 / 337 | Bass rest / Loop rest / Drum rest | Bass / Bells / Drums | same |
| 115 | Arc time | **Swell cycle** | **Arc time** |
| 116-122 | Move I-VII | I-VII (Chord weights) | same |
| 129 / 263 / 264 | Drum mode / Drum vary / Drum seed | Generated-Custom / Variation / kit picker | (Hits 0) / Vary / none |
| 265 / 283 / 284 | Fade in / Drum wait / Drum stagger | Piece change card | Entry page |
| 274-277 | Pad/Bells/Bass/Drums in | Off/Play/Guide | same |
| 279-288 | Stutter depth/rate/build/step/pad/bells/bass/drums | Glitch layer | FX > Glitch |
| 316 / 325 | Bass mode / Bass wander | Mode / Wander | same |
| 326 | Backdrop | Backdrop | same |
| 338-342 | Drop-outs, Drop length/random/layers/drums | Drop-outs card | Drop-outs pages |
| 343-347 | Auto stutter… | Auto stutter card | FX > Auto stutter |

The plain names (Tempo, Density, Reverb, Size, Glide, Fifth, Tune, the Bass Osc/Filter settings, the drum track's 22 fields) are not listed.

## 5. Device controls (`app/ui.c` `input()`)

| Control | Tap | Hold / combo |
|---|---|---|
| HOME | Song | +SELECT: tempo |
| ENV / ARP / LFO / SEQ | Pad / Bells / Bass / Drums | EDIT+: mute that layer; GLO+: solo it |
| FX | FX (list page) | held 2 s: new drum patterns |
| GLO | Setup | SEL held then GLO: stutter while held; GLO + black key: solo a track |
| SEL | into the first child (400 ms) or the FX row under the cursor; double: up a level | SEL + black key: that track's Kit page; SEL + OCT: prev/next page across every page |
| EDIT | next chord on the bar | EDIT + F3/G3: undo/redo; EDIT + black key: mute a track; confirms a clear |
| SAVE | save | 1.5 s: CLEAR PIECE?, then EDIT within 6 s |
| PLAY | grow / rest | |
| REC | freeze / thaw | at power-on: update mode |
| OCT- / OCT+ | bell octave ±1 | both at power-on: calibration |
| SELECT encoder | the page along this level (or the cursor on FX) | |
| ALGORITHM encoder | the scale (8 modes, loads its note pool) | |
| PRESET encoder | the piece (1 of 8) | |
| Knobs 1-4 | the page's four values | |
| Keys | add or remove a note from the scale; on the Kit pages the white keys are the 16 steps (tap: off/hit/accent; hold 300 ms: Step page) | |
| MASTER | output gain | |

Holding any button alone (except PLAY) for 900 ms shows its help card. Autosave happens after 4 s quiet, only while resting.

The FM-1's own button labels are ARP, LFO, ENV, SEQ, GLO, HOME, SEL, EDIT, REC, PLAY, OCT, ALGORITHM and PRESET. AMB-1 reuses them: ARP is Bells, LFO is Bass, ENV is Pad, SEQ is Drums, GLO is Setup.

## 6. Device page tree

```
Song (HOME)          Tempo | Density | Evolve | Drift
 ├ Key & Scale       Key | Scale | Motion
 ├ Entry             Fade in | Drum wait | Stagger
 ├ Chord weights(+2) I II III IV | V VI VII
 ├ Rest chance       Drums | Bass | Bells | Arc time
 └ Drop-outs(+2)     Chance | Length | Random | Layers | Drum tracks
Pad (ENV)            Level | Swell | Bright | Colour(Rhodes/Voices)
 ├ Pad voice         Voice(library) | Attack | Release | Cutoff
 ├ Envelope          Length | Hold
 ├ Choir(+2)         Triangle | Saw | Sine | Form1 Q | Form2 Q | Form2 mix | Body
 ├ E-piano           FM index | Idx<Brt | Idx<Swl | 2nd harm
 ├ Width & Range     Width | Low | High
 └ Vowels            From | To | Vibrato | Vib rate
Bells (ARP)          Level | Tone | Octave | Decay
 ├ Bell voice        Voice | FM index | Idx decay | "Strike"(=Bell idx+)
 ├ Strike            Idx dec+ | Attack | Attack +
 ├ Humanize          Tilt | Oct % | Timing
 ├ Op 3              Ratio | Level | Noise
 ├ Loop pan / Loop pitch / Loop index / Loop decay / Loop ratio   Loop 1-4 each
 └ FM ratios(+2)     Ratio 1-5
Bass (LFO)           Level | Octave | Glide | Fifth
 ├ Bass voice        Voice | Level | Sub | Release
 ├ Sequence          Mode | Rate | Gate | Gate spread
 ├ Arp               Order | Range
 ├ Rhythm(+2)        Density | Steps | Rotate | Accent | Leap
 ├ Bass feel         Timing | Velocity | Wander
 ├ Osc 1             Wave | Warp | Harmonic
 ├ Osc 2(+2)         Level | Shape | Octave | Warp | Detune
 ├ Envelope + Send   Attack | Reverb
 └ Filter            Cutoff | Resonance | Filter env | Drive
Drums (SEQ)          Level | Hits | Swing | Vary
 ├ Kit               Track | Type | Voice | Hits(track)
 │  └ Pattern        Steps | Turn | Chokes | MIDI note
 │     ├ Sound       (per machine: Note/Body/Tuning | Follow | Decay | Sweep)
 │     ├ Sound 2     (Speed | Click/Noise/Metal/Bend/Reson/2nd harm | Drive/Snap/Ratio/Bursts | Tone)
 │     ├ Mix         Level | Pan | Reverb | Delay
 │     └ Track FX    Filter | Crush | Stutter
 └ Groove & locks    Hat tone | Choke | Locks follow | Variety
   [hidden] Step 1-3 (hold a step key): Machine | Pitch | Level | Chance / Decay | Colour | Shape | Sweep / Sweep speed | Tone
FX (FX, a list)      Delay | Reverb | Size | Drive
 ├ Delay             Time | Feedback | Return | To verb
 ├ Reverb(+2)        Decay | Damping | Bandw | Modul | Return
 ├ Tape              Tone | Low cut | Wow
 ├ Echoplex          Feedback | Tone | Return
 ├ Glitch(+2)        Depth | Rate | Build | Step | Pad | Bells | Bass | Drum tracks
 └ Auto stutter(+2)  On | Every | Chance | Length | Random
Setup (GLO)          Tune | Ctl ch | Speaker | Lights
 ├ MIDI              MIDI out | CC out | Clock in
 ├ MIDI in           Pad in | Bells in | Bass in | Drums in
 └ Audio & start     Autoplay | Backdrop | Output | USB audio
```

That is 7 top pages, 12 hand-made sub-pages, 3 hidden Step pages, and 46 pages generated from the editor's cards. "(+2)" marks a card too big for one page, so it continues on a second. The pages come from these places:
- the hand-made pages: `ui.c` VIEW_NAME, VIEW_PARENT, VIEW_BTN, VIEW_KNOB and KNOB_LABEL;
- the generated pages: `app/menu.gen.h`, written by `tools/gen_menu.mjs` from `layout.js` (its NAME/SHORT maps rename pages, and COVERED lists the settings the hand-made pages already own).

## 7. Editor layout (`web/editor/layout.js`, `index.html`)

**Top bar:**
- Connect FM-1 / Try without a device
- the piece picker and the piece name
- Save / Load (a JSON file), Mixer, Undo / Redo, Clear piece
- Listen (USB audio, record master or stems)

**Rail:** Song, Pad, Bells, Bass, Drums, FX, Glitch, Setup. **Mixer strip:** the four layers' level, mute and solo.

| Layer | Cards |
|---|---|
| Song | Key & Tempo · Generative (Density, Evolve, Drift, Motion) · Piece change · Chord weights · Rest chance · Drop-outs |
| Pad | Sound (Level, Type, Brightness, Swell) · Envelope · Choir* · E-piano* · Filter & Width · Range · Vowels* |
| Bells | Sound (Level, Damping, Octave) · Strike · Decay · Humanize · Op 3 · Loops (a 4-column table) · FM ratios |
| Bass | Sound · Sequence · Arp* · Rhythm* · Bass feel · Osc 1 · Osc 2 · Envelope · Send · Filter |
| Drums | Groove · Step locks · Kit (the step grid, the 6 starting kits, the per-track sound, Generated/Custom, New pattern) |
| FX | Delay · Reverb · Tape · Echoplex · Output |
| Glitch | Stutter (with a hold button) · Stutter on · Auto stutter |
| Setup | Tuning & MIDI · MIDI in · Start-up & screen · Audio out |

\* Shown only for one pad type or one bass mode.

Each layer's Sound card also has a voice library: Preset (copy from any piece) and My sounds (save, rename, delete).

## 8. Where the device and the editor disagree

**Grouping:**
- Motion: Song > Key & Scale on the device; Song > Generative in the editor.
- Glitch: under FX on the device; its own layer in the editor.
- Drive: FX's top page vs FX > Output.
- Reverb Size: FX's top page vs the Reverb card.
- Clock in: the MIDI page vs the MIDI in card.

**The same settings, split differently:**
- Pad envelope and filter: Pad voice + Envelope + Width & Range on the device; Envelope + Filter & Width + Range in the editor.
- Bass: Bass voice (Level, Sub, Release) on the device; Osc 1 and Envelope in the editor.
- Bell tilt: under Humanize on the device; under Decay in the editor.

**Names:**
- Arc time / Swell cycle
- Bell tone: "Tone" / "Damping"
- Pad tone: "Colour" / "Type"
- Vary / Variation
- Build / Build-up
- Step / Velocity step
- To verb / To reverb
- Ctl ch / Control ch
- the scale and dotted-time labels (see section 3)

**Mislabel:** the Bell voice page's "Strike" knob sets Strike index.

**Only on the device:**
- Lights
- Speaker: shown twice, once as Speaker on Setup (the inverse) and once as Output on Audio & start

**Only in the editor:**
- Drum mode, Drum seed (the kit picker), the piece name, renaming and deleting voices, resetting a card, the step grid, level faders in the mixer

**Behaviour:**
- Clear piece clears the step locks on the device but not in the editor.
- Save is flash on the device but a JSON download in the editor.

**Stale text:**
- the `ui.c` header comment (lines 1-13)
- "THE ROOT STAYS (SETUP)"
- the SETUP and BELLS help cards
- the OCT "UPDATE MODE" help
- "263 settings" in `docs/REMOTE.md` (it is 348)

## 9. The data model

- **Size:** 8 pieces. 348 settings (`P_NPARAMS`), with room for 352 (`PROJ_NPAR_MAX`). The flash layout is `PROJ_FORMAT` 5: 160 settings in `OBJ_PROJ` and 188 of 192 in `OBJ_KIT`.
- **A piece holds:**
  - `par[352]`
  - the scale pool (pitch-class bits)
  - a name (11 characters, empty means the recipe's name)
  - up to 96 step locks: key = track<<9 | step<<5 | field, where the fields are the 9 sound fields, level and chance
- **Recipes:** settings 0-27 are each piece's own recipe values; 28+ are the defaults; 130-261 come from its default kit.
- **Drums:** 6 tracks × 22 fields at `130 + 22t + k` (machine…gen turn). Drawn patterns are 16-bit hit and accent masks, with 1-16 steps.
- **Global (shared by all pieces):** Tune, MIDI out, Ctl chan, CC out, Audio out, Fade in, USB audio, Autoplay, Backdrop, 273-288 (clock in, the MIDI in ports, the stutter, Drum wait/stagger), and the mutes. The mutes and the stutter are never saved.
- **Retired:** 28-31 and 108-112.
- **Protocol** (`docs/REMOTE.md`, `app/remote.c`): SysEx `F0 7D 41`, by index. Commands HELLO, INFO, GET, SET, TRIG, REGEN, VOICES, VOICE, NAME, LOCKS, LOCKSET. Settings also go by CC (the first 73) and by NRPN. Program change picks the piece.

## 10. What a rename touches

| Kind | Safe? | What to do |
|---|---|---|
| Screen text, help, hints, page names, card titles, manual | yes | edit `ui.c`, `layout.js`, `gen_menu.mjs` NAME/SHORT, MANUAL; regenerate `menu.gen.h`; update the scenario tests that `expect` text, and `words.tsv` (add new entries, keep the old files) |
| Setting names (the PARAMS table) | device yes, **editor files no** | add an old→new alias map in `editor.js` Load; regenerate `params.json` and the REMOTE.md table |
| Piece and kit names | yes | `amb.c` PIECES, `kit.js`, `gen_kits.mjs`; the voice labels follow |
| Code identifiers (V_GARDEN, en_, layer ids) | yes | internal only |
| USB name, hub id, build name | needs care | update the editor and Android device regexes in the same change |
| `.amb1.json`, CLAP id and state tag, Android appId, kit magic, localStorage keys | **breaks existing data** | keep them, or read the old one and write the new one |

