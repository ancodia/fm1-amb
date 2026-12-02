# Remote control

A DAW, a controller or the editor can set every sound setting of KHARAYO over USB MIDI, and sees what the panel changes.
There are 349 settings (numbered from 0, in the order of the table below). The panel has pages for the ones you turn while it runs and the ones that shape a sound; the rest (the
pad's breath and formants, the lead's FM, the bass, the drum kit, the echo, tape and plate, the generative odds) are on its Deep pages or
set from the computer, and every one but the FM-1's own setup is kept with each patch.

This file's table is made from the code (`tools/gen_remote_doc.sh`): it is what this build does.

## The control channel

Everything below is heard on one MIDI channel, **16** unless you change **Ctl chan** (by NRPN or SysEx; it
is global, like Tune). Other channels are not touched. As before, a note on channel 1 adds or removes its note from the
scale, and MIDI clock and start/stop drive the grid.

| Message | Does |
|---|---|
| CC | sets one of the first 73 settings in the table. The CC's 0..127 is spread over the setting's range, so a DAW lane has its whole travel; 127 is the setting's top |
| NRPN | sets any setting, exactly. CC 99 (MSB): 0 for settings 0..127, 1 for 128..255, 2 for 256 and up. CC 98 (LSB): the setting's number (minus 128 or 256 for the later pages). Then CC 6 (MSB) and CC 38 (LSB): the value minus the setting's lowest, in 14 bits. CC 6 alone is enough for values under 128 |
| Program change | picks the patch (0..7) |

CC 7 (volume), 10 (pan), 64 (sustain) and the channel modes (120 and up) are not used, so a DAW's channel strip can't change a setting by mistake.

## What goes out

With **CC out** on (setting 124, on by default, global), a change made on the panel, or by a new patch, goes out on the control
channel as the setting's CC (an NRPN for the settings with no CC), eight messages a frame. A setting that came *from*
the computer is not sent back to it, so a lane that is being recorded or automated does not fight itself. Nothing is sent at power-on.

The generative notes still go out as before: the pad on channel 1, the lead on 2, the bass on 3, the drums on 10 (GM kick 36,
closed hat 42, open hat 46), and the clock.

## SysEx

`F0 7D 41 CMD ... F7` (7D is the non-commercial ID; the editor speaks this). A value is three 7-bit bytes: the value plus 2^20, most
significant first. A count or index is two bytes, 7 bits each.

| Command | Request | Answer |
|---|---|---|
| `01` HELLO | | `01 VERSION NSETTINGS(2) NRECIPE(2) NPIECES` (the FM-1 adds `PIECE HASH(4)`: the patch playing, and a 28-bit hash of the settings table, so a computer that has the table need not ask for it) |
| `02` INFO | `02 INDEX(2)` | `02 INDEX(2) FLAGS GROUP CC LO(3) HI(3) DEFAULT(3) NAME...` (CC 127: none; FLAGS bit 0: global, bit 1: retired (the setting is ignored: see The drum kit); the name is 15 characters at most) |
| `03` GET | optional `03 FIRST(2) N(2)` | `03 FIRST(2) N(2) VALUE(3) x N`: the settings now, of the patch playing, from FIRST, at most 128 (with no FIRST and N: the first 128; read the rest by asking from 128) |
| `04` SET | `04 N(2) (INDEX(2) VALUE(3)) x N`, 64 at most | `04 TAKEN(2)`; each is set as the knob would, kept and marked unsaved |
| `05` TRIG | `05 TRACK VELOCITY` | `05 TRACK`: a drum track (0..5) plays one hit, so you can hear its sound; velocity 0..127 (100: a plain hit) |
| `06` REGEN | `06` | `06`: new patterns for every drum track that is on (steps, hits and turn drawn from its machine, seeded by `Drum seed`, which moves on), Drum mode generated, Hits up from 0. The panel's SEL does the same. GET the settings after |
| `07` VOICES | `07 KIND START(2)` | `07 KIND TOTAL(2) START(2) N`, then N names, each `LENGTH CHARS...`: the voice library's entries of a kind (0 pad, 1 lead, 2 bass, 3 drums) from START, at most 24 a frame. The library is the eight patches' voices, the same sound once, and for the drums the six machines' stock voices first |
| `08` VOICE | `08 KIND ENTRY(2) TRACK` | `08 KIND ENTRY(2) TRACK`: entry ENTRY of the library into the layer (kind 3: into the drum TRACK 0..5; its level, place, choke and pattern stay). GET the settings after |
| `09` NAME | `09 PIECE` or `09 PIECE LENGTH CHARS...` | `09 PIECE LENGTH CHARS...`: the name of patch PIECE 0..7, after setting it when LENGTH and CHARS (0 to 11 printable ASCII characters) were sent; LENGTH 0 gives the patch its own name again. The names are saved with the project. Error 3: no such patch, or a character that is not text |
| `0F` LOCKS | `0F` | `0F N(2) (KEY(2) VALUE(3)) x N`: the step locks of the patch playing, by key. The device also sends this frame on its own when the panel changes a lock or the patch changes (protocol 5) |
| `10` LOCKSET | `10 N(2) (KEY(2) VALUE(3)) x N`, 64 at most | `0F ...` (all the locks, as LOCKS): each lock is set as the panel would, kept and marked unsaved. A VALUE of -32768 takes a lock away. A key or value out of range is left out (protocol 5) |
| `7F` | | `7F CODE`: 1 unknown command, 2 frame too short, 3 no such setting (or no such kind or entry) |

The editor reads INFO for every setting once, so a newer firmware with more settings needs no new editor. To read or write a
patch, pick it by program change, then GET or SET. SET does not save. SAVE on the panel does, and so does the autosave, but only while the universe is stopped and the pad has faded: while it plays, what you set from the computer is kept only until power-off unless you press SAVE.

## The drum kit

The Drums layer is six tracks. Each plays one voice of a chosen **machine** (Off, Kick, Snare, Metal, FM, Tone, Noise) and has its
own settings, named `T1 machine` .. `T6 gen turn`: pitch, whether it follows the chord's root, length, pitch drop and its speed,
colour and shape (what they mean depends on the machine), tone, level, place, reverb and echo sends, which track it cuts short,
and the MIDI note it sends on channel 10. Tracks 1 to 3 are what the drums always were: the kick, the closed hat (which cuts the
open one short) and the open hat; tracks 4 to 6 start off.

**Hits** (the panel's knob) picks the patterns: at 0 the patterns you draw play as drawn (*custom*); above 0 each track's ring is
generated, and Hits is how many hits it has. **Drum mode** (0 generated, 1 drawn) forces drawn patterns at any Hits, for the editor.
A generated ring is made from Hits and the track's own `gen hits` (the most hits it takes, at Hits 100), `gen turn` and `steps`. Drawn:
a track's `hits lo` and `hits hi` are bits 1 to 8 and 9 to 16 of its steps, `acc lo` and `acc hi` the accented ones, and `steps` its
length (1 to 16; the tracks can have different lengths). Nothing rests in drawn patterns, and only the hand's looseness varies.
The mode, the patterns and the sounds are kept with each patch, and every patch starts with a kit of its own (the editor's starting kits).

**Drum vary** (0..100) is how much the generated patterns live: each bar a track may turn a step, gain or lose a hit, move its accent
or play a soft ghost note, never far from where Hits put it. At 0 nothing moves. **Drum seed** is the seed of the last new pattern (REGEN):
the same seed on the same machines gives the same patterns. A track turned on that has no hits gets its machine's.

The nine settings the thump and hats had before the kit (Kick drop, Kick glide, Kick decay, Hat decay, Kick lvl, Closed lvl, Open
lvl, Hat metal, Hat noise) are **retired**: they keep their numbers (so no other number moves) and do nothing. A project saved before the
kit has them, and they become the same settings of tracks 1 to 3 when it is loaded. `Hat choke` is still the time a cut-short hit takes.

## Sound over USB

The FM-1 is also a USB audio input ("KHARAYO FM-1", 44.1 kHz, stereo): a computer can record or play what it makes, with no extra
setup. The recording is taken before the MASTER knob unless **Audio out** is set to *USB only* (setting 262, global, on/off):
then the speaker and the headphones are silent while a computer has the FM-1 set up, the whole sound goes over USB, and MASTER
sets its level. With no computer there (unplugged, or a charger) the speaker plays whatever is set, so the FM-1 can't be left
silent. The panel's header shows **USB** while the speaker is off. The editor's **Listen** button plays the USB audio in the
browser (and **Record** saves it as a WAV); it offers to switch to USB only so the sound isn't heard twice.

## Not yet

The notes of a DAW playing the pad, lead, bass or drums directly (planned: each layer a source, generated or MIDI).

## The settings

## Step locks

A step of a drum track can play with a sound of its own: hold a step key on the panel (or right-click it in the editor) and set what differs from the track. A lock is a key and a value.

`KEY = TRACK << 9 | STEP << 5 | FIELD`, TRACK 0..5, STEP 0..15.

| FIELD | the lock | VALUE |
|---|---|---|
| 0 | machine | the machine (0 Off .. 6 Noise) |
| 1 | pitch | as the track's `pitch` |
| 2 | follow chord | 0 or 1 |
| 3 | decay | ms; -1 auto |
| 4 | sweep | as the track's `sweep` |
| 5 | sweep time | as the track's `sweep t` |
| 6 | colour | 0..100 |
| 7 | shape | 0..100 |
| 8 | tone | -1 auto, 0..100 |
| 24 | velocity | 1..100: how hard the step hits (instead of a hit's or an accent's) |
| 25 | chance | 0..100: how likely the step is to play |

A locked pitch also moves the MIDI note the step sends on channel 10, by the same distance. The locks belong to the patch and are saved with the project. A step turned off has none.

With generated patterns (Hits above 0) and `Lock follow` 0 (Steps), STEP is the step: any hit that lands there plays with the lock. With `Lock follow` 1 (Hits), STEP is the hit's number in the ring before it is turned (0 is the first hit), so a lock stays with its hit when the pattern turns. `Variety` gives each generated hit a pitch, level, chance and decay of its own; a lock of yours wins over it.

| # | Setting | Group | Range | Default | CC | NRPN |
|---|---|---|---|---|---|---|
| 0 | Pad | Pad | 0..100 | 60 | 2 | 0/0 |
| 1 | Lead | Lead | 0..100 | 65 | 3 | 0/1 |
| 2 | Bass | Bass | 0..100 | 45 | 4 | 0/2 |
| 3 | Drums | Drums | 0..100 | 40 | 5 | 0/3 |
| 4 | Density | Macro | 0..100 | 40 | 8 | 0/4 |
| 5 | Evolve | Macro | 0..100 | 35 | 9 | 0/5 |
| 6 | Drift | Macro | 0..100 | 25 | 11 | 0/6 |
| 7 | Hits | Drums | 0..100 | 35 | 12 | 0/7 |
| 8 | Echo | FX | 0..100 | 45 | 13 | 0/8 |
| 9 | Echo time | FX | 0..5 | 3 | 14 | 0/9 |
| 10 | Reverb | FX | 0..100 | 65 | 15 | 0/10 |
| 11 | Size | FX | 0..100 | 80 | 16 | 0/11 |
| 12 | Bright | Macro | 0..100 | 40 | 17 | 0/12 |
| 13 | Swell | Macro | 0..100 | 60 | 18 | 0/13 |
| 14 | Lead tone | Lead | 0..100 | 50 | 19 | 0/14 |
| 15 | Motion | Macro | 0..100 | 50 | 20 | 0/15 |
| 16 | Tune | Global | -50..50 | 0 | 21 | 0/16 |
| 17 | MIDI out | Global | 0..1 | 1 | 22 | 0/17 |
| 18 | Tempo | Macro | 30..200 | 72 | 23 | 0/18 |
| 19 | Root | Macro | 0..11 | 2 | 24 | 0/19 |
| 20 | Mode | Macro | 0..7 | 1 | 25 | 0/20 |
| 21 | Lead oct | Lead | -2..2 | 0 | 26 | 0/21 |
| 22 | Pad tone | Pad | 0..1 | 0 | 27 | 0/22 |
| 23 | Bass oct | Bass | -1..2 | 0 | 28 | 0/23 |
| 24 | Glide | Bass | 0..100 | 20 | 29 | 0/24 |
| 25 | Fifth | Bass | 0..100 | 35 | 30 | 0/25 |
| 26 | Swing | Drums | 0..100 | 0 | 31 | 0/26 |
| 27 | Hats | Drums | 0..100 | 50 | 70 | 0/27 |
| 28 | Kick drop | Drums | 10..60 | 22 | 71 | 0/28 |
| 29 | Kick glide | Drums | 2..100 | 12 | 72 | 0/29 |
| 30 | Kick decay | Drums | 50..2000 | 450 | 73 | 0/30 |
| 31 | Hat decay | Drums | 10..400 | 60 | 74 | 0/31 |
| 32 | Hat choke | Drums | 5..100 | 20 | 75 | 0/32 |
| 33 | Bass sine | Bass | 0..100 | 75 | 76 | 0/33 |
| 34 | Bass sub | Bass | 0..100 | 30 | 77 | 0/34 |
| 35 | Bass 2nd | Bass | 0..60 | 30 | 78 | 0/35 |
| 36 | Bass atk | Bass | 10..8000 | 2500 | 79 | 0/36 |
| 37 | Bass rel | Bass | 50..10000 | 4000 | 80 | 0/37 |
| 38 | Bass verb | Bass | 0..50 | 8 | 81 | 0/38 |
| 39 | Echo fb | FX | -1..95 | -1 | 82 | 0/39 |
| 40 | Plate dec | FX | -1..995 | -1 | 83 | 0/40 |
| 41 | Plate damp | FX | 0..95 | 45 | 84 | 0/41 |
| 42 | Plate bw | FX | 10..100 | 60 | 85 | 0/42 |
| 43 | Plate mod | FX | 0..100 | 100 | 86 | 0/43 |
| 44 | Plex fb | FX | 0..90 | 55 | 87 | 0/44 |
| 45 | Plex tone | FX | 5..100 | 35 | 88 | 0/45 |
| 46 | Tape tone | FX | 10..100 | 55 | 89 | 0/46 |
| 47 | Tape low | FX | 0..30 | 3 | 90 | 0/47 |
| 48 | Wow | FX | 0..20 | 3 | 91 | 0/48 |
| 49 | Echo>plate | FX | 0..100 | 35 | 92 | 0/49 |
| 50 | Echo ret | FX | 0..150 | 75 | 93 | 0/50 |
| 51 | Plex ret | FX | 0..150 | 30 | 94 | 0/51 |
| 52 | Plate ret | FX | 0..200 | 130 | 95 | 0/52 |
| 53 | Drive | FX | 10..150 | 36 | 96 | 0/53 |
| 54 | Lead idx | Lead | 0..100 | 15 | 97 | 0/54 |
| 55 | Lead idx+ | Lead | 10..120 | 65 | 102 | 0/55 |
| 56 | Lead fade | Lead | 10..2000 | 350 | 103 | 0/56 |
| 57 | Lead fade+ | Lead | 0..6000 | 2600 | 104 | 0/57 |
| 58 | Lead ring | Lead | 10..100 | 42 | 105 | 0/58 |
| 59 | Lead tilt | Lead | -100..200 | 60 | 106 | 0/59 |
| 60 | Strike | Lead | 1..100 | 4 | 107 | 0/60 |
| 61 | Strike+ | Lead | 0..100 | 56 | 108 | 0/61 |
| 62 | Lead 8ve | Lead | 0..60 | 8 | 109 | 0/62 |
| 63 | Jitter | Lead | 0..1000 | 260 | 110 | 0/63 |
| 64 | Lane1 pan | Lead | -100..100 | -60 | 111 | 0/64 |
| 65 | Lane2 pan | Lead | -100..100 | 35 | 112 | 0/65 |
| 66 | Lane3 pan | Lead | -100..100 | 70 | 113 | 0/66 |
| 67 | Lane4 pan | Lead | -100..100 | -25 | 114 | 0/67 |
| 68 | Lane1 reg | Lead | 36..96 | 72 | 115 | 0/68 |
| 69 | Lane2 reg | Lead | 36..96 | 67 | 116 | 0/69 |
| 70 | Lane3 reg | Lead | 36..96 | 79 | 117 | 0/70 |
| 71 | Lane4 reg | Lead | 36..96 | 62 | 118 | 0/71 |
| 72 | Lane1 idx | Lead | 20..300 | 100 | 119 | 0/72 |
| 73 | Lane2 idx | Lead | 20..300 | 55 | - | 0/73 |
| 74 | Lane3 idx | Lead | 20..300 | 150 | - | 0/74 |
| 75 | Lane4 idx | Lead | 20..300 | 80 | - | 0/75 |
| 76 | Lane1 dec | Lead | 20..300 | 100 | - | 0/76 |
| 77 | Lane2 dec | Lead | 20..300 | 135 | - | 0/77 |
| 78 | Lane3 dec | Lead | 20..300 | 75 | - | 0/78 |
| 79 | Lane4 dec | Lead | 20..300 | 160 | - | 0/79 |
| 80 | Lane1 rat | Lead | -2..2 | 0 | - | 0/80 |
| 81 | Lane2 rat | Lead | -2..2 | 0 | - | 0/81 |
| 82 | Lane3 rat | Lead | -2..2 | 1 | - | 0/82 |
| 83 | Lane4 rat | Lead | -2..2 | -1 | - | 0/83 |
| 84 | Ratio 1 | Lead | 50..800 | 100 | - | 0/84 |
| 85 | Ratio 2 | Lead | 50..800 | 200 | - | 0/85 |
| 86 | Ratio 3 | Lead | 50..800 | 300 | - | 0/86 |
| 87 | Ratio 4 | Lead | 50..800 | 350 | - | 0/87 |
| 88 | Ratio 5 | Lead | 50..800 | 477 | - | 0/88 |
| 89 | Pad rise | Pad | 10..60 | 40 | - | 0/89 |
| 90 | Pad hang | Pad | 40..85 | 55 | - | 0/90 |
| 91 | Pad fall | Pad | 60..100 | 90 | - | 0/91 |
| 92 | Pad breath | Pad | 10..120 | 40 | - | 0/92 |
| 93 | Formant Q1 | Pad | 10..100 | 45 | - | 0/93 |
| 94 | Formant Q2 | Pad | 10..100 | 30 | - | 0/94 |
| 95 | Formant 2 | Pad | 0..100 | 50 | - | 0/95 |
| 96 | Pad body | Pad | 0..100 | 45 | - | 0/96 |
| 97 | Wave tri | Pad | 0..200 | 140 | - | 0/97 |
| 98 | Wave saw | Pad | 0..200 | 45 | - | 0/98 |
| 99 | Wave sine | Pad | 0..200 | 60 | - | 0/99 |
| 100 | FM keys idx | Pad | 0..40 | 4 | - | 0/100 |
| 101 | FM keys br | Pad | 0..40 | 10 | - | 0/101 |
| 102 | FM keys sw | Pad | 0..40 | 10 | - | 0/102 |
| 103 | FM keys 2nd | Pad | 0..60 | 12 | - | 0/103 |
| 104 | Pad cut | Pad | 200..4000 | 700 | - | 0/104 |
| 105 | Pad spread | Pad | 0..100 | 100 | - | 0/105 |
| 106 | Pad low | Pad | 36..60 | 48 | - | 0/106 |
| 107 | Pad high | Pad | 65..90 | 77 | - | 0/107 |
| 108 | Kick lvl | Drums | 0..200 | 100 | - | 0/108 |
| 109 | Closed lvl | Drums | 0..200 | 20 | - | 0/109 |
| 110 | Open lvl | Drums | 0..200 | 14 | - | 0/110 |
| 111 | Hat metal | Drums | 0..100 | 50 | - | 0/111 |
| 112 | Hat noise | Drums | 0..100 | 60 | - | 0/112 |
| 113 | Bass skip | Gen | 0..100 | 30 | - | 0/113 |
| 114 | Lead skip | Gen | 0..100 | 15 | - | 0/114 |
| 115 | Period | Gen | 5..120 | 35 | - | 0/115 |
| 116 | Move I | Gen | 0..100 | 40 | - | 0/116 |
| 117 | Move II | Gen | 0..100 | 20 | - | 0/117 |
| 118 | Move III | Gen | 0..100 | 10 | - | 0/118 |
| 119 | Move IV | Gen | 0..100 | 30 | - | 0/119 |
| 120 | Move V | Gen | 0..100 | 30 | - | 0/120 |
| 121 | Move VI | Gen | 0..100 | 30 | - | 0/121 |
| 122 | Move VII | Gen | 0..100 | 4 | - | 0/122 |
| 123 | Ctl chan | Global | 1..16 | 16 | - | 0/123 |
| 124 | CC out | Global | 0..1 | 1 | - | 0/124 |
| 125 | Mute pad | Pad | 0..1 | 0 | - | 0/125 |
| 126 | Mute lead | Lead | 0..1 | 0 | - | 0/126 |
| 127 | Mute bass | Bass | 0..1 | 0 | - | 0/127 |
| 128 | Mute drums | Drums | 0..1 | 0 | - | 1/0 |
| 129 | Drum mode | Drums | 0..1 | 0 | - | 1/1 |
| 130 | T1 machine | Drums | 0..6 | 1 | - | 1/2 |
| 131 | T1 pitch | Drums | 0..127 | 36 | - | 1/3 |
| 132 | T1 follow | Drums | 0..1 | 1 | - | 1/4 |
| 133 | T1 decay | Drums | -1..4000 | 450 | - | 1/5 |
| 134 | T1 sweep | Drums | 10..80 | 22 | - | 1/6 |
| 135 | T1 sweep t | Drums | 1..200 | 12 | - | 1/7 |
| 136 | T1 colour | Drums | 0..100 | 0 | - | 1/8 |
| 137 | T1 shape | Drums | 0..100 | 0 | - | 1/9 |
| 138 | T1 tone | Drums | -1..100 | -1 | - | 1/10 |
| 139 | T1 level | Drums | 0..200 | 100 | - | 1/11 |
| 140 | T1 pan | Drums | -100..100 | 0 | - | 1/12 |
| 141 | T1 reverb | Drums | 0..100 | 10 | - | 1/13 |
| 142 | T1 echo | Drums | 0..100 | 0 | - | 1/14 |
| 143 | T1 chokes | Drums | 0..6 | 0 | - | 1/15 |
| 144 | T1 note | Drums | 0..127 | 36 | - | 1/16 |
| 145 | T1 hits lo | Drums | 0..255 | 17 | - | 1/17 |
| 146 | T1 hits hi | Drums | 0..255 | 17 | - | 1/18 |
| 147 | T1 acc lo | Drums | 0..255 | 1 | - | 1/19 |
| 148 | T1 acc hi | Drums | 0..255 | 0 | - | 1/20 |
| 149 | T1 steps | Drums | 1..16 | 16 | - | 1/21 |
| 150 | T1 gen hits | Drums | 0..16 | 5 | - | 1/22 |
| 151 | T1 gen turn | Drums | 0..15 | 0 | - | 1/23 |
| 152 | T2 machine | Drums | 0..6 | 3 | - | 1/24 |
| 153 | T2 pitch | Drums | 0..127 | 60 | - | 1/25 |
| 154 | T2 follow | Drums | 0..1 | 0 | - | 1/26 |
| 155 | T2 decay | Drums | -1..4000 | 60 | - | 1/27 |
| 156 | T2 sweep | Drums | 10..80 | 10 | - | 1/28 |
| 157 | T2 sweep t | Drums | 1..200 | 12 | - | 1/29 |
| 158 | T2 colour | Drums | 0..100 | 50 | - | 1/30 |
| 159 | T2 shape | Drums | 0..100 | 60 | - | 1/31 |
| 160 | T2 tone | Drums | -1..100 | -1 | - | 1/32 |
| 161 | T2 level | Drums | 0..200 | 20 | - | 1/33 |
| 162 | T2 pan | Drums | -100..100 | 40 | - | 1/34 |
| 163 | T2 reverb | Drums | 0..100 | 20 | - | 1/35 |
| 164 | T2 echo | Drums | 0..100 | 8 | - | 1/36 |
| 165 | T2 chokes | Drums | 0..6 | 3 | - | 1/37 |
| 166 | T2 note | Drums | 0..127 | 42 | - | 1/38 |
| 167 | T2 hits lo | Drums | 0..255 | 68 | - | 1/39 |
| 168 | T2 hits hi | Drums | 0..255 | 68 | - | 1/40 |
| 169 | T2 acc lo | Drums | 0..255 | 0 | - | 1/41 |
| 170 | T2 acc hi | Drums | 0..255 | 0 | - | 1/42 |
| 171 | T2 steps | Drums | 1..16 | 12 | - | 1/43 |
| 172 | T2 gen hits | Drums | 0..16 | 7 | - | 1/44 |
| 173 | T2 gen turn | Drums | 0..15 | 2 | - | 1/45 |
| 174 | T3 machine | Drums | 0..6 | 3 | - | 1/46 |
| 175 | T3 pitch | Drums | 0..127 | 60 | - | 1/47 |
| 176 | T3 follow | Drums | 0..1 | 0 | - | 1/48 |
| 177 | T3 decay | Drums | -1..4000 | -1 | - | 1/49 |
| 178 | T3 sweep | Drums | 10..80 | 10 | - | 1/50 |
| 179 | T3 sweep t | Drums | 1..200 | 12 | - | 1/51 |
| 180 | T3 colour | Drums | 0..100 | 50 | - | 1/52 |
| 181 | T3 shape | Drums | 0..100 | 60 | - | 1/53 |
| 182 | T3 tone | Drums | -1..100 | -1 | - | 1/54 |
| 183 | T3 level | Drums | 0..200 | 14 | - | 1/55 |
| 184 | T3 pan | Drums | -100..100 | -30 | - | 1/56 |
| 185 | T3 reverb | Drums | 0..100 | 20 | - | 1/57 |
| 186 | T3 echo | Drums | 0..100 | 8 | - | 1/58 |
| 187 | T3 chokes | Drums | 0..6 | 0 | - | 1/59 |
| 188 | T3 note | Drums | 0..127 | 46 | - | 1/60 |
| 189 | T3 hits lo | Drums | 0..255 | 0 | - | 1/61 |
| 190 | T3 hits hi | Drums | 0..255 | 0 | - | 1/62 |
| 191 | T3 acc lo | Drums | 0..255 | 0 | - | 1/63 |
| 192 | T3 acc hi | Drums | 0..255 | 0 | - | 1/64 |
| 193 | T3 steps | Drums | 1..16 | 7 | - | 1/65 |
| 194 | T3 gen hits | Drums | 0..16 | 3 | - | 1/66 |
| 195 | T3 gen turn | Drums | 0..15 | 3 | - | 1/67 |
| 196 | T4 machine | Drums | 0..6 | 0 | - | 1/68 |
| 197 | T4 pitch | Drums | 0..127 | 52 | - | 1/69 |
| 198 | T4 follow | Drums | 0..1 | 0 | - | 1/70 |
| 199 | T4 decay | Drums | -1..4000 | 180 | - | 1/71 |
| 200 | T4 sweep | Drums | 10..80 | 15 | - | 1/72 |
| 201 | T4 sweep t | Drums | 1..200 | 30 | - | 1/73 |
| 202 | T4 colour | Drums | 0..100 | 60 | - | 1/74 |
| 203 | T4 shape | Drums | 0..100 | 40 | - | 1/75 |
| 204 | T4 tone | Drums | -1..100 | 50 | - | 1/76 |
| 205 | T4 level | Drums | 0..200 | 60 | - | 1/77 |
| 206 | T4 pan | Drums | -100..100 | 0 | - | 1/78 |
| 207 | T4 reverb | Drums | 0..100 | 15 | - | 1/79 |
| 208 | T4 echo | Drums | 0..100 | 5 | - | 1/80 |
| 209 | T4 chokes | Drums | 0..6 | 0 | - | 1/81 |
| 210 | T4 note | Drums | 0..127 | 38 | - | 1/82 |
| 211 | T4 hits lo | Drums | 0..255 | 16 | - | 1/83 |
| 212 | T4 hits hi | Drums | 0..255 | 16 | - | 1/84 |
| 213 | T4 acc lo | Drums | 0..255 | 0 | - | 1/85 |
| 214 | T4 acc hi | Drums | 0..255 | 0 | - | 1/86 |
| 215 | T4 steps | Drums | 1..16 | 16 | - | 1/87 |
| 216 | T4 gen hits | Drums | 0..16 | 0 | - | 1/88 |
| 217 | T4 gen turn | Drums | 0..15 | 0 | - | 1/89 |
| 218 | T5 machine | Drums | 0..6 | 0 | - | 1/90 |
| 219 | T5 pitch | Drums | 0..127 | 64 | - | 1/91 |
| 220 | T5 follow | Drums | 0..1 | 0 | - | 1/92 |
| 221 | T5 decay | Drums | -1..4000 | 250 | - | 1/93 |
| 222 | T5 sweep | Drums | 10..80 | 10 | - | 1/94 |
| 223 | T5 sweep t | Drums | 1..200 | 12 | - | 1/95 |
| 224 | T5 colour | Drums | 0..100 | 40 | - | 1/96 |
| 225 | T5 shape | Drums | 0..100 | 40 | - | 1/97 |
| 226 | T5 tone | Drums | -1..100 | 50 | - | 1/98 |
| 227 | T5 level | Drums | 0..200 | 50 | - | 1/99 |
| 228 | T5 pan | Drums | -100..100 | 20 | - | 1/100 |
| 229 | T5 reverb | Drums | 0..100 | 20 | - | 1/101 |
| 230 | T5 echo | Drums | 0..100 | 10 | - | 1/102 |
| 231 | T5 chokes | Drums | 0..6 | 0 | - | 1/103 |
| 232 | T5 note | Drums | 0..127 | 39 | - | 1/104 |
| 233 | T5 hits lo | Drums | 0..255 | 0 | - | 1/105 |
| 234 | T5 hits hi | Drums | 0..255 | 0 | - | 1/106 |
| 235 | T5 acc lo | Drums | 0..255 | 0 | - | 1/107 |
| 236 | T5 acc hi | Drums | 0..255 | 0 | - | 1/108 |
| 237 | T5 steps | Drums | 1..16 | 16 | - | 1/109 |
| 238 | T5 gen hits | Drums | 0..16 | 0 | - | 1/110 |
| 239 | T5 gen turn | Drums | 0..15 | 0 | - | 1/111 |
| 240 | T6 machine | Drums | 0..6 | 0 | - | 1/112 |
| 241 | T6 pitch | Drums | 0..127 | 72 | - | 1/113 |
| 242 | T6 follow | Drums | 0..1 | 0 | - | 1/114 |
| 243 | T6 decay | Drums | -1..4000 | 120 | - | 1/115 |
| 244 | T6 sweep | Drums | 10..80 | 10 | - | 1/116 |
| 245 | T6 sweep t | Drums | 1..200 | 12 | - | 1/117 |
| 246 | T6 colour | Drums | 0..100 | 50 | - | 1/118 |
| 247 | T6 shape | Drums | 0..100 | 50 | - | 1/119 |
| 248 | T6 tone | Drums | -1..100 | 50 | - | 1/120 |
| 249 | T6 level | Drums | 0..200 | 50 | - | 1/121 |
| 250 | T6 pan | Drums | -100..100 | -20 | - | 1/122 |
| 251 | T6 reverb | Drums | 0..100 | 20 | - | 1/123 |
| 252 | T6 echo | Drums | 0..100 | 10 | - | 1/124 |
| 253 | T6 chokes | Drums | 0..6 | 0 | - | 1/125 |
| 254 | T6 note | Drums | 0..127 | 37 | - | 1/126 |
| 255 | T6 hits lo | Drums | 0..255 | 0 | - | 1/127 |
| 256 | T6 hits hi | Drums | 0..255 | 0 | - | 2/0 |
| 257 | T6 acc lo | Drums | 0..255 | 0 | - | 2/1 |
| 258 | T6 acc hi | Drums | 0..255 | 0 | - | 2/2 |
| 259 | T6 steps | Drums | 1..16 | 16 | - | 2/3 |
| 260 | T6 gen hits | Drums | 0..16 | 0 | - | 2/4 |
| 261 | T6 gen turn | Drums | 0..15 | 0 | - | 2/5 |
| 262 | Audio out | Global | 0..1 | 0 | - | 2/6 |
| 263 | Drum mutate | Drums | 0..100 | 35 | - | 2/7 |
| 264 | Drum seed | Drums | 0..9999 | 0 | - | 2/8 |
| 265 | Fade in | Global | 0..32 | 8 | - | 2/9 |
| 266 | T1 mute | Drums | 0..1 | 0 | - | 2/10 |
| 267 | T2 mute | Drums | 0..1 | 0 | - | 2/11 |
| 268 | T3 mute | Drums | 0..1 | 0 | - | 2/12 |
| 269 | T4 mute | Drums | 0..1 | 0 | - | 2/13 |
| 270 | T5 mute | Drums | 0..1 | 0 | - | 2/14 |
| 271 | T6 mute | Drums | 0..1 | 0 | - | 2/15 |
| 272 | USB audio | Global | 0..1 | 0 | - | 2/16 |
| 273 | Clock in | Global | 0..1 | 1 | - | 2/17 |
| 274 | Pad in | Global | 0..2 | 1 | - | 2/18 |
| 275 | Lead in | Global | 0..2 | 1 | - | 2/19 |
| 276 | Bass in | Global | 0..2 | 1 | - | 2/20 |
| 277 | Drums in | Global | 0..1 | 1 | - | 2/21 |
| 278 | Stutter | Glitch | 0..1 | 0 | - | 2/22 |
| 279 | Stutter depth | Glitch | 0..100 | 100 | - | 2/23 |
| 280 | Stutter rate | Glitch | 0..3 | 0 | - | 2/24 |
| 281 | Stutter build | Glitch | 0..16 | 6 | - | 2/25 |
| 282 | Stutter step | Glitch | 0..40 | 12 | - | 2/26 |
| 283 | Drum wait | Global | -1..32 | -1 | - | 2/27 |
| 284 | Drum stagger | Global | -1..8 | -1 | - | 2/28 |
| 285 | Stutter pad | Glitch | 0..1 | 0 | - | 2/29 |
| 286 | Stutter lead | Glitch | 0..1 | 0 | - | 2/30 |
| 287 | Stutter bass | Glitch | 0..1 | 0 | - | 2/31 |
| 288 | Stutter drums | Glitch | 0..63 | 63 | - | 2/32 |
| 289 | Vowel from | Drums | 0..5 | 0 | - | 2/33 |
| 290 | Vowel to | Drums | 0..5 | 3 | - | 2/34 |
| 291 | Vibrato | Drums | 0..40 | 0 | - | 2/35 |
| 292 | Vib rate | Drums | -1..100 | -1 | - | 2/36 |
| 293 | Bass wave | Drums | 0..3 | 0 | - | 2/37 |
| 294 | Bass cut | Drums | 0..100 | 100 | - | 2/38 |
| 295 | Bass res | Drums | 0..100 | 0 | - | 2/39 |
| 296 | Bass filt env | Drums | 0..100 | 0 | - | 2/40 |
| 297 | Bass drive | Drums | 0..100 | 0 | - | 2/41 |
| 298 | Lead op3 rat | Drums | 0..100 | 50 | - | 2/42 |
| 299 | Lead op3 lvl | Drums | 0..100 | 0 | - | 2/43 |
| 300 | Lead noise | Drums | 0..100 | 0 | - | 2/44 |
| 301 | T1 filter | Drums | -100..100 | 0 | - | 2/45 |
| 302 | T1 crush | Drums | 0..100 | 0 | - | 2/46 |
| 303 | T2 filter | Drums | -100..100 | 0 | - | 2/47 |
| 304 | T2 crush | Drums | 0..100 | 0 | - | 2/48 |
| 305 | T3 filter | Drums | -100..100 | 0 | - | 2/49 |
| 306 | T3 crush | Drums | 0..100 | 0 | - | 2/50 |
| 307 | T4 filter | Drums | -100..100 | 0 | - | 2/51 |
| 308 | T4 crush | Drums | 0..100 | 0 | - | 2/52 |
| 309 | T5 filter | Drums | -100..100 | 0 | - | 2/53 |
| 310 | T5 crush | Drums | 0..100 | 0 | - | 2/54 |
| 311 | T6 filter | Drums | -100..100 | 0 | - | 2/55 |
| 312 | T6 crush | Drums | 0..100 | 0 | - | 2/56 |
| 313 | Lock follow | Drums | 0..1 | 0 | - | 2/57 |
| 314 | Variety | Drums | 0..100 | 0 | - | 2/58 |
| 315 | Autoplay | Global | 0..1 | 1 | - | 2/59 |
| 316 | Bass mode | Bass | 0..3 | 0 | - | 2/60 |
| 317 | Bass rate | Bass | 0..3 | 1 | - | 2/61 |
| 318 | Bass shape | Bass | 0..3 | 0 | - | 2/62 |
| 319 | Bass range | Bass | 1..3 | 1 | - | 2/63 |
| 320 | Bass density | Bass | 0..100 | 50 | - | 2/64 |
| 321 | Bass gate | Bass | 5..100 | 60 | - | 2/65 |
| 322 | Bass gate var | Bass | 0..100 | 0 | - | 2/66 |
| 323 | Bass timing | Bass | 0..40 | 0 | - | 2/67 |
| 324 | Bass vel var | Bass | 0..100 | 0 | - | 2/68 |
| 325 | Bass walk | Bass | 0..100 | 0 | - | 2/69 |
| 326 | Visual | Global | 0..2 | 0 | - | 2/70 |
| 327 | Bass steps | Drums | 1..16 | 16 | - | 2/71 |
| 328 | Bass rotate | Drums | 0..15 | 0 | - | 2/72 |
| 329 | Bass accent | Drums | 0..100 | 8 | - | 2/73 |
| 330 | Bass leap | Drums | 0..100 | 50 | - | 2/74 |
| 331 | Osc2 level | Drums | 0..100 | 0 | - | 2/75 |
| 332 | Osc2 shape | Drums | 0..300 | 200 | - | 2/76 |
| 333 | Osc2 oct | Drums | -2..2 | 1 | - | 2/77 |
| 334 | Osc detune | Drums | 0..100 | 7 | - | 2/78 |
| 335 | Osc1 warp | Drums | 0..100 | 50 | - | 2/79 |
| 336 | Osc2 warp | Drums | 0..100 | 50 | - | 2/80 |
| 337 | Drum skip | Drums | 0..100 | 15 | - | 2/81 |
| 338 | Dropout | Drums | 0..100 | 0 | - | 2/82 |
| 339 | Dropout length | Drums | 0..4 | 2 | - | 2/83 |
| 340 | Dropout random | Drums | 0..100 | 0 | - | 2/84 |
| 341 | Dropout layers | Drums | 0..7 | 7 | - | 2/85 |
| 342 | Dropout drums | Drums | 0..63 | 63 | - | 2/86 |
| 343 | Auto stutter | Drums | 0..1 | 0 | - | 2/87 |
| 344 | Auto every | Drums | 1..16 | 4 | - | 2/88 |
| 345 | Auto chance | Drums | 0..100 | 100 | - | 2/89 |
| 346 | Auto length | Drums | 0..5 | 2 | - | 2/90 |
| 347 | Auto random | Drums | 0..100 | 0 | - | 2/91 |
| 348 | Deep pages | Global | 0..1 | 1 | - | 2/92 |
