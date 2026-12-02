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
