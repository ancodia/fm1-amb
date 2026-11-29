# Remote control

A DAW, a controller or the editor can set every sound setting of AMB-1 over USB MIDI, and sees what the panel changes.
There are 125 settings. The panel shows 28 of them; the rest (the pad's breath and formants, the bells' FM, the bass, the
kick and hats, the echo, tape and plate, the generative odds) are set from the computer only, and are kept with each piece.

This file's table is made from the code (`tools/gen_remote_doc.sh`): it is what this build does. The list in
[REMOTE-PARAMS-DRAFT.md](REMOTE-PARAMS-DRAFT.md) is the plan it came from.

## The control channel

Everything below is heard on one MIDI channel, **16** unless you change **Ctl chan** (setting 123, by NRPN or SysEx; it
is global, like Tune). Other channels are not touched. As before, a note on channel 1 adds or removes its note from the
scale, and MIDI clock and start/stop drive the grid.

| Message | Does |
|---|---|
| CC | sets one of the first 73 settings in the table. The CC's 0..127 is spread over the setting's range, so a DAW lane has its whole travel; 127 is the setting's top |
| NRPN | sets any setting, exactly. CC 99 (MSB): 0 for settings 0..127, 1 for 128 and up. CC 98 (LSB): the setting's number (minus 128 for the second page). Then CC 6 (MSB) and CC 38 (LSB): the value minus the setting's lowest, in 14 bits. CC 6 alone is enough for values under 128 |
| Program change | picks the piece (0..7) |

CC 7 (volume), 10 (pan), 64 (sustain) and the channel modes (120 and up) are not used, so a DAW's channel strip can't change a setting by mistake.

## What goes out

With **CC out** on (setting 124, on by default, global), a change made on the panel, or by a new piece, goes out on the control
channel as the setting's CC (an NRPN for the settings with no CC), eight messages a frame. A setting that came *from*
the computer is not sent back to it, so a lane that is being recorded or automated does not fight itself. Nothing is sent at power-on.

The generative notes still go out as before: the pad on channel 1, the bells on 2, the bass on 3, the pulse on 10 (GM kick 36,
closed hat 42, open hat 46), and the clock.

## SysEx

`F0 7D 41 CMD ... F7` (7D is the non-commercial ID; the editor speaks this). A value is three 7-bit bytes: the value plus 2^20, most
significant first. A count or index is two bytes, 7 bits each.

| Command | Request | Answer |
|---|---|---|
| `01` HELLO | | `01 VERSION NSETTINGS(2) NRECIPE(2) NPIECES` |
| `02` INFO | `02 INDEX(2)` | `02 INDEX(2) FLAGS GROUP CC LO(3) HI(3) DEFAULT(3) NAME...` (CC 127: none; FLAGS bit 0: global; the name is 15 characters at most) |
| `03` GET | | `03 N(2) VALUE(3) x N`: the settings now, of the piece playing |
| `04` SET | `04 N(2) (INDEX(2) VALUE(3)) x N`, 64 at most | `04 TAKEN(2)`; each is set as the knob would, kept and marked unsaved |
| `7F` | | `7F CODE`: 1 unknown command, 2 frame too short, 3 no such setting |

The editor reads INFO for every setting once, so a newer firmware with more settings needs no new editor. To read or write a
piece, pick it by program change, then GET or SET. SET does not save. SAVE on the panel does, and so does the autosave, but only while the garden is resting and the pad has faded: while it plays, what you set from the computer is kept only until power-off unless you press SAVE.

## Not yet

The notes of a DAW playing the pad, bells, bass or drums directly (planned: each layer a source, generated or MIDI).

## The settings

| # | Setting | Group | Range | Default | CC | NRPN |
|---|---|---|---|---|---|---|
| 0 | Pad | Pad | 0..100 | 60 | 2 | 0/0 |
| 1 | Bells | Bells | 0..100 | 65 | 3 | 0/1 |
| 2 | Bass | Bass | 0..100 | 45 | 4 | 0/2 |
| 3 | Pulse | Pulse | 0..100 | 40 | 5 | 0/3 |
| 4 | Density | Macro | 0..100 | 40 | 8 | 0/4 |
| 5 | Evolve | Macro | 0..100 | 35 | 9 | 0/5 |
| 6 | Drift | Macro | 0..100 | 25 | 11 | 0/6 |
| 7 | Hits | Pulse | 0..100 | 35 | 12 | 0/7 |
| 8 | Echo | Space | 0..100 | 45 | 13 | 0/8 |
| 9 | Echo time | Space | 0..5 | 3 | 14 | 0/9 |
| 10 | Reverb | Space | 0..100 | 65 | 15 | 0/10 |
| 11 | Size | Space | 0..100 | 80 | 16 | 0/11 |
| 12 | Bright | Macro | 0..100 | 40 | 17 | 0/12 |
| 13 | Swell | Macro | 0..100 | 60 | 18 | 0/13 |
| 14 | Bell tone | Bells | 0..100 | 50 | 19 | 0/14 |
| 15 | Motion | Macro | 0..100 | 50 | 20 | 0/15 |
| 16 | Tune | Global | -50..50 | 0 | 21 | 0/16 |
| 17 | MIDI out | Global | 0..1 | 1 | 22 | 0/17 |
| 18 | Tempo | Macro | 30..120 | 72 | 23 | 0/18 |
| 19 | Root | Macro | 0..11 | 2 | 24 | 0/19 |
| 20 | Mode | Macro | 0..7 | 1 | 25 | 0/20 |
| 21 | Bell oct | Bells | -2..2 | 0 | 26 | 0/21 |
| 22 | Pad tone | Pad | 0..1 | 0 | 27 | 0/22 |
| 23 | Bass oct | Bass | -1..1 | 0 | 28 | 0/23 |
| 24 | Glide | Bass | 0..100 | 20 | 29 | 0/24 |
| 25 | Fifth | Bass | 0..100 | 35 | 30 | 0/25 |
| 26 | Swing | Pulse | 0..100 | 0 | 31 | 0/26 |
| 27 | Hats | Pulse | 0..100 | 50 | 70 | 0/27 |
| 28 | Kick drop | Pulse | 10..60 | 22 | 71 | 0/28 |
| 29 | Kick glide | Pulse | 2..100 | 12 | 72 | 0/29 |
| 30 | Kick decay | Pulse | 50..2000 | 450 | 73 | 0/30 |
| 31 | Hat decay | Pulse | 10..400 | 60 | 74 | 0/31 |
| 32 | Hat choke | Pulse | 5..100 | 20 | 75 | 0/32 |
| 33 | Bass sine | Bass | 0..100 | 75 | 76 | 0/33 |
| 34 | Bass sub | Bass | 0..100 | 45 | 77 | 0/34 |
| 35 | Bass 2nd | Bass | 0..60 | 12 | 78 | 0/35 |
| 36 | Bass atk | Bass | 10..8000 | 2500 | 79 | 0/36 |
| 37 | Bass rel | Bass | 50..10000 | 4000 | 80 | 0/37 |
| 38 | Bass verb | Bass | 0..50 | 8 | 81 | 0/38 |
| 39 | Echo fb | Space | -1..95 | -1 | 82 | 0/39 |
| 40 | Plate dec | Space | -1..995 | -1 | 83 | 0/40 |
| 41 | Plate damp | Space | 0..95 | 45 | 84 | 0/41 |
| 42 | Plate bw | Space | 10..100 | 60 | 85 | 0/42 |
| 43 | Plate mod | Space | 0..100 | 100 | 86 | 0/43 |
| 44 | Plex fb | Space | 0..90 | 55 | 87 | 0/44 |
| 45 | Plex tone | Space | 5..100 | 35 | 88 | 0/45 |
| 46 | Tape tone | Space | 10..100 | 55 | 89 | 0/46 |
| 47 | Tape low | Space | 0..30 | 3 | 90 | 0/47 |
| 48 | Wow | Space | 0..20 | 3 | 91 | 0/48 |
| 49 | Echo>plate | Space | 0..100 | 35 | 92 | 0/49 |
| 50 | Echo ret | Space | 0..150 | 75 | 93 | 0/50 |
| 51 | Plex ret | Space | 0..150 | 30 | 94 | 0/51 |
| 52 | Plate ret | Space | 0..200 | 130 | 95 | 0/52 |
| 53 | Drive | Space | 10..150 | 36 | 96 | 0/53 |
| 54 | Bell idx | Bells | 0..100 | 15 | 97 | 0/54 |
| 55 | Bell idx+ | Bells | 10..120 | 65 | 102 | 0/55 |
| 56 | Bell fade | Bells | 10..2000 | 350 | 103 | 0/56 |
| 57 | Bell fade+ | Bells | 0..6000 | 2600 | 104 | 0/57 |
| 58 | Bell ring | Bells | 10..100 | 42 | 105 | 0/58 |
| 59 | Bell tilt | Bells | -100..200 | 60 | 106 | 0/59 |
| 60 | Strike | Bells | 1..100 | 4 | 107 | 0/60 |
| 61 | Strike+ | Bells | 0..100 | 56 | 108 | 0/61 |
| 62 | Bell 8ve | Bells | 0..60 | 8 | 109 | 0/62 |
| 63 | Humanize | Bells | 0..1000 | 260 | 110 | 0/63 |
| 64 | Loop1 pan | Bells | -100..100 | -60 | 111 | 0/64 |
| 65 | Loop2 pan | Bells | -100..100 | 35 | 112 | 0/65 |
| 66 | Loop3 pan | Bells | -100..100 | 70 | 113 | 0/66 |
| 67 | Loop4 pan | Bells | -100..100 | -25 | 114 | 0/67 |
| 68 | Loop1 reg | Bells | 36..96 | 72 | 115 | 0/68 |
| 69 | Loop2 reg | Bells | 36..96 | 67 | 116 | 0/69 |
| 70 | Loop3 reg | Bells | 36..96 | 79 | 117 | 0/70 |
| 71 | Loop4 reg | Bells | 36..96 | 62 | 118 | 0/71 |
| 72 | Loop1 idx | Bells | 20..300 | 100 | 119 | 0/72 |
| 73 | Loop2 idx | Bells | 20..300 | 55 | - | 0/73 |
| 74 | Loop3 idx | Bells | 20..300 | 150 | - | 0/74 |
| 75 | Loop4 idx | Bells | 20..300 | 80 | - | 0/75 |
| 76 | Loop1 dec | Bells | 20..300 | 100 | - | 0/76 |
| 77 | Loop2 dec | Bells | 20..300 | 135 | - | 0/77 |
| 78 | Loop3 dec | Bells | 20..300 | 75 | - | 0/78 |
| 79 | Loop4 dec | Bells | 20..300 | 160 | - | 0/79 |
| 80 | Loop1 rat | Bells | -2..2 | 0 | - | 0/80 |
| 81 | Loop2 rat | Bells | -2..2 | 0 | - | 0/81 |
| 82 | Loop3 rat | Bells | -2..2 | 1 | - | 0/82 |
| 83 | Loop4 rat | Bells | -2..2 | -1 | - | 0/83 |
| 84 | Ratio 1 | Bells | 50..800 | 100 | - | 0/84 |
| 85 | Ratio 2 | Bells | 50..800 | 200 | - | 0/85 |
| 86 | Ratio 3 | Bells | 50..800 | 300 | - | 0/86 |
| 87 | Ratio 4 | Bells | 50..800 | 350 | - | 0/87 |
| 88 | Ratio 5 | Bells | 50..800 | 477 | - | 0/88 |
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
| 100 | Rhodes idx | Pad | 0..40 | 4 | - | 0/100 |
| 101 | Rhodes br | Pad | 0..40 | 10 | - | 0/101 |
| 102 | Rhodes sw | Pad | 0..40 | 10 | - | 0/102 |
| 103 | Rhodes 2nd | Pad | 0..60 | 12 | - | 0/103 |
| 104 | Pad cut | Pad | 200..4000 | 700 | - | 0/104 |
| 105 | Pad spread | Pad | 0..100 | 100 | - | 0/105 |
| 106 | Pad low | Pad | 36..60 | 48 | - | 0/106 |
| 107 | Pad high | Pad | 65..90 | 77 | - | 0/107 |
| 108 | Kick lvl | Pulse | 0..200 | 100 | - | 0/108 |
| 109 | Closed lvl | Pulse | 0..200 | 20 | - | 0/109 |
| 110 | Open lvl | Pulse | 0..200 | 14 | - | 0/110 |
| 111 | Hat metal | Pulse | 0..100 | 50 | - | 0/111 |
| 112 | Hat noise | Pulse | 0..100 | 60 | - | 0/112 |
| 113 | Bass rest | Gen | 0..100 | 30 | - | 0/113 |
| 114 | Loop rest | Gen | 0..100 | 15 | - | 0/114 |
| 115 | Arc time | Gen | 5..120 | 35 | - | 0/115 |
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
| 126 | Mute bells | Bells | 0..1 | 0 | - | 0/126 |
| 127 | Mute bass | Bass | 0..1 | 0 | - | 0/127 |
| 128 | Mute pulse | Pulse | 0..1 | 0 | - | 1/0 |
