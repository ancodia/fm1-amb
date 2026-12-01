# AMB-1 for the M-VAVE FM-1

AMB-1 turns the M-VAVE FM-1 into a generative ambient machine, inspired by Brian Eno's
*Music for Airports*. It plays itself from the moment it's switched on: breathing voices, soft
bells on tape loops of unequal length, a gliding bass and quiet Euclidean percussion, all through
a tape echo, a long tape loop and a plate reverb. You don't perform it, you tend it: pick a piece
and a scale, take notes out, put them back, and let it grow.

![AMB-1's screen: the garden](docs/img/screen-garden.png) ![Voices](docs/img/screen-voices.png) ![Frozen](docs/img/screen-frozen.png)

A deep-purple screen with a peach accent, and a slowly evolving mandala turning behind every page (the Backdrop setting turns it still or off). The editor wears the same look, in the browser, in the CLAP plug-in and in the Android app:

![The editor on the Pad layer](docs/img/editor-pad.png)

- **Try it in your browser** (no FM-1 needed): <https://charlesvestal.github.io/fm1-amb/emu/>
- **Install it** (Chrome or Edge, with the FM-1 plugged in): <https://charlesvestal.github.io/fm1-amb/install/>
- **Read the manual**: <https://charlesvestal.github.io/fm1-amb/manual/> (source: [docs/MANUAL.md](docs/MANUAL.md))
- **Download the firmware file**: [releases](https://github.com/charlesvestal/fm1-amb/releases)

Installing it is at your own risk, though it's hard to get stuck: the web installer can put
M-VAVE's own firmware back, and an FM-1 that fails to start twice comes up in a safe mode the
installer can reach.

## In short

| | |
|---|---|
| Keys | The scale: each key adds its note or takes it out |
| PLAY · REC · EDIT | Grow / rest · freeze · the next chord |
| HOME · ENV · ARP · LFO · SEQ · FX · GLO | The pages: Song, Pad, Bells, Bass, Drums, FX, Setup; KNOB 1–4 set their values, a layer's level on KNOB 1 |
| SELECT | The previous or next page of the level you are on; with HOME held, the tempo |
| SEL | Click: into the page's menu (Pad → Pad voice, Drums → Kit → Drum). Click twice: back up |
| ALGORITHM · PRESETS | The mode · the piece (eight of them) |
| OCT− / OCT+ | The bells' octave |
| SAVE | Saves; held 1.5 s, asks to clear the piece (press SAVE again to confirm) |

### Shortcuts

| Do this | To get this |
|---|---|
| Hold **FX** for 2 s | New drum patterns, from any page |
| Hold **SEL**, press **OCT+ / OCT−** | Step through every page, one after the other |
| Hold **SEL**, press one of the first six black keys (F♯3 G♯3 A♯3 C♯4 D♯4 F♯4) | Open that drum track's Kit page |
| Hold **EDIT**, press one of those six keys | Mute or unmute that drum track |
| Hold **EDIT**, press **ENV / ARP / LFO / SEQ** | Mute or unmute the pad / bells / bass / drums (lit = muted while EDIT is held) |
| Hold **GLO**, press **ENV / ARP / LFO / SEQ** or one of those six keys | Solo that layer or drum track (the others of its kind are muted); again, everything back on (lit = sounding while GLO is held) |
| Hold **EDIT**, press the first white key (F3) | **Undo** |
| Hold **EDIT**, press the second white key (G3) | **Redo** |
| Hold **SEL + GLO** | Stutter the drums while held |
| Hold **HOME**, turn **SELECT** | The tempo, from any page |
| Hold **SAVE** 1.5 s, then press **SAVE** | Clear the piece (pad, bells and bass silent, no drum machines). Anything else cancels. Undoable |
| Hold **OCT+ and OCT−** 5 s | Update mode |
| Kit and Drum pages: the white keys | The 16 steps of the selected drum track (a tap: off, hit, accent). **Hold** one: the Step pages, that step's own sound (machine, pitch, level, chance, decay ...) while you hold it |

Undo keeps about 128 steps of what the panel and the editor change (a knob sweep is one step, as are a
voice, new patterns, a scale key and a clear); MIDI control changes from a DAW are not kept, and a new
piece starts afresh.

### The menus

| Page | Pages below it (click SEL) |
|---|---|
| Song | Key & Scale (key, scale, motion), Entry (fade in, drum wait, stagger), Chord weights (2), Rest chance |
| Pad | Pad voice, Envelope, Choir (2), E-piano, Width & Range |
| Bells | Bell voice, Strike, Humanize, Loop pan, pitch, index, decay, ratio, FM ratios (2) |
| Bass | Bass voice, Pattern (2: mode, rate, order, range, density, gate), Bass feel, Shape + Send |
| Drums | Kit (Track, Type, Voice, Hits), then Pattern, then Sound, Sound 2 and Mix (the track's, in the words of its machine); Groove & locks (also Lock follow and Variety) |
| FX | A list of effects: Delay, Reverb (2 pages), Tape, Echoplex, Glitch (2 pages) |
| Setup | MIDI, MIDI in, Audio & start (with Autoplay), Audio out |

Every setting of the editor is on one page here, in the editor's own groups (a test checks that none is missing or twice). **FX** shows its effects as a list: turn SELECT to move the cursor, click SEL to go into the effect (Glitch is one of them), click twice to come back to the same row. The other pages leave FX with their buttons. On the **Kit** page, **Type**
picks a kind of drum (Kick, Snare, Metal, FM, Tone, Noise, or All) and **Voice** then scrolls only the voices
of that kind.

### The editor, the plug-in and MIDI

- **Web editor** (`web/editor`): every setting, the mixer, the voice library and kit, undo and redo, saving a piece
  to a file. Rename the piece in the box beside the piece selector (up to 11 letters; saved with the project and
  shown on the FM-1). **Clear piece** is there too. It follows the piece you choose on the panel.
- **Your own sounds:** save any layer's sound (or a drum track's) under a name from the editor; it joins the voice list on the panel and in the editor. New controls: pad vowels and vibrato, bass wave and filter, bell op 3 and strike noise, a drum track's tone and crush.
- **Step locks:** hold a step to give it its own machine, pitch, level, chance and sound settings, saved with the piece, in generated patterns too (Lock follow, Variety); right-click a step in the editor (SysEx `LOCKS` / `LOCKSET`, protocol 5).
- **Bass patterns:** the bass can be a drone, an arp, a pattern made from the seed, or a pulse, with rate, gate, timing, velocity and wander. **Autoplay** (Setup) chooses whether the FM-1 plays when it is switched on.
- **Glitch:** a hold-to-stutter button (SEL + GLO) and Depth, Rate, Build-up and Velocity step, under FX on the panel; Glitch 2 picks the parts that stutter (pad, bells, bass, which drum tracks). A new piece's drums can be placed with Drum wait and Stagger (Song > Entry).
- **Scope:** a faint trace of what is selected runs behind the screen: the layer on the Pad, Bells and Bass pages, the track on the drum pages, the whole mix on Song, FX and Setup.
- **CLAP plug-in** (`plugin/`): every setting is a DAW parameter, and the editor is its fixed 960×640 window, over the
  FM-1's second USB MIDI port ("MIDI 2"), so the browser editor and a DAW can both be connected. See [plugin/README.md](plugin/README.md).
- **MIDI:** notes in on a layer's channel play it, MIDI clock in drives the tempo, and the control channel (16 by
  default) takes CC, NRPN, program change (the piece) and SysEx. Panel changes go out too, including the piece.
  The full protocol, with the piece-name command, is in [docs/REMOTE.md](docs/REMOTE.md).

Hold any button for a second and a card says what it does.

AMB-1 also tells the [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) what its screen
shows, over USB: the page and its knobs, a knob's value as it turns, the piece, the chord as it moves,
and what each button did.

The [manual](https://charlesvestal.github.io/fm1-amb/manual/) has the rest.

## Building and testing

AMB-1 is an app on [fm1-base](https://github.com/charlesvestal/fm1-base) (`base/`, a git submodule); clone with
`--recursive`. The toolchain and prerequisites are in [BUILDING.md](BUILDING.md):

```
sh tests/run_tests.sh                                  # the instrument, the app in a simulator, the web builds
./build.sh                                             # app/build/amb.fwsc
python3 base/tools/fm1_install.py app/build/amb.fwsc   # install it over USB
```

`tools/gen_screenshots.sh` remakes the docs' screenshots (the FM-1's screen from the simulator, the editor from headless Chromium; see [BUILDING.md](BUILDING.md)).

`app/build/host/amb_host SCRIPT OUTDIR` runs the whole app on a computer from a script
(`tests/scenarios/*.amb`), with audio and screenshots coming out. `./build.sh --web` builds the same code for the
browser (the emulator); `web/app/build.sh` builds the engine alone into a web app for phone and desktop.

## Credits

The idea comes from Brian Eno's generative music: *Music for Airports*' tape loops of unequal
length, and the echo chain of *Discreet Music*. The reverb is Jon Dattorro's plate ("Effect Design,
Part 1", JAES 1997), as in [FoMni-1](https://github.com/charlesvestal/fm1-fomni); the Euclidean
rhythms are Godfried Toussaint's reading of Bjorklund's algorithm. AMB-1 is built on
[fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). The idea of running
FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/). MPL-2.0 (0.9 and earlier:
GPL-3.0-only); see [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 are trademarks of their owners. AMB-1 is not affiliated with M-VAVE, Brian Eno or
Hügelton Instruments.
