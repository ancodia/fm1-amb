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
