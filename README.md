# KHR-1 for the M-VAVE FM-1

dregan.dev

KHR-1 turns the M-VAVE FM-1 into a generative ambient machine: a pad, a lead, a bass and quiet Euclidean drums that
compose themselves, through a tape echo, a long tape loop and a plate reverb. You steer it more than you play it. Pick a
patch and a scale, take notes out and put them back, and let it grow; press PLAY when you are ready (Autoplay, in Setup,
can start it at switch-on instead).

It has grown into a small instrument of its own:

- **Shape every layer**: FM pads with vowels and vibrato, bells, a bass that can be a drone, an arp, a pattern or a pulse,
  and six drum tracks with their own machines, tone, crush, chokes and drop-outs. Hold a step to lock its own sound, and
  stutter, undo, solo and mute from the panel.
- **Keep your sounds**: eight named patches that remember everything, and your own sounds saved on the device.
- **Play with others**: MIDI clock in and out, notes in on each layer's channel, every setting on a CC or NRPN, USB audio
  (with separate stems for your DAW) and a second MIDI port for the editor.
- **Edit it anywhere**: a browser editor, a CLAP plug-in for your DAW and an Android app, all showing the same pages as
  the device, plus a copy of the firmware in the browser to try without an FM-1.

![KHR-1's start-up screen](docs/img/screen-splash.png) ![The Song page](docs/img/screen-universe.png) ![A Shape page](docs/img/screen-shape.png)

A deep-purple screen with a peach accent, and a slowly evolving mandala turning behind every page (the Visual setting turns it still or off). The editor wears the same look, in the browser, in the CLAP plug-in and in the Android app:

![The editor on the Pad layer](docs/img/editor-pad.png)

- **Try it in your browser** (no FM-1 needed): <https://ancodia.github.io/khr-1/emu/>
- **Install it** (Chrome or Edge, with the FM-1 plugged in): <https://ancodia.github.io/khr-1/install/>
- **Read the manual**: <https://ancodia.github.io/khr-1/manual/> (source: [docs/MANUAL.md](docs/MANUAL.md))
- **Download the firmware file**: [releases](https://github.com/ancodia/khr-1/releases)

Installing it is at your own risk, though it's hard to get stuck: the web installer can put
M-VAVE's own firmware back, and an FM-1 that fails to start twice comes up in a safe mode the
installer can reach.

> KHR-1 is a fork of [AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal, under the same
> licence (MPL-2.0). It does not read AMB-1's saved patches or `.amb1.json` files: a name, a storage tag and
> a file format changed, on purpose. See [docs/NAMES-AND-MENUS.md](docs/NAMES-AND-MENUS.md) for what became what.

## In short

| | |
|---|---|
| Keys | The scale: each key adds its note or takes it out |
| PLAY · REC · EDIT | Run / stop · hold the chord · the next chord |
| HOME · ENV · ARP · LFO · SEQ · FX · GLO | The layers: Song, Pad, Lead, Bass, Drums, FX, Setup. A layer's button opens its **Play** page (four knobs to turn while it runs); pressed again, **Shape**, then **Deep**, then Play again |
| SELECT | The previous or next page of the depth you are on, round (on Play: the next layer); with HOME held, the tempo |
| SEL | Click: down a depth (Play → Shape → Deep). Click twice: back up |
| ALGORITHM · PRESETS | The mode · the patch (eight of them) |
| OCT− / OCT+ | The lead's octave |
| SAVE | Saves; held 1.5 s, asks to clear the patch (press EDIT to confirm) |

### Shortcuts

| Do this | To get this |
|---|---|
| Hold **FX** for 2 s | New drum patterns, from any page |
| Hold **SEL**, press **OCT+ / OCT−** | Step through every page, one after the other |
| Hold **SEL**, press one of the first six black keys (F♯3 G♯3 A♯3 C♯4 D♯4 F♯4) | Open that drum track's Kit page |
| Hold **EDIT**, press one of those six keys | Mute or unmute that drum track |
| Hold **EDIT**, press **ENV / ARP / LFO / SEQ** | Mute or unmute the pad / lead / bass / drums (lit = muted while EDIT is held) |
| Hold **GLO**, press **ENV / ARP / LFO / SEQ** or one of those six keys | Solo that layer or drum track (the others of its kind are muted); again, everything back on (lit = sounding while GLO is held) |
| Hold **EDIT**, press the first white key (F3) | **Undo** |
| Hold **EDIT**, press the second white key (G3) | **Redo** |
| Hold **SEL + GLO** | Stutter the drums while held |
| Hold **HOME**, turn **SELECT** | The tempo, from any page |
| Hold **SAVE** 1.5 s, then press **EDIT** | Clear the patch (pad, lead and bass silent, no drum machines, no step locks). Anything else cancels. Undoable |
| Hold **OCT+ and OCT−** while switching on | Calibrate the panel |
| Hold **REC** while switching on | Update mode |
| Kit and Pattern pages: the white keys | The 16 steps of the selected drum track (a tap: off, hit, accent). **Hold** one: the Step pages, that step's own sound (machine, pitch, level, chance, decay ...) while you hold it |

Undo keeps about 128 steps of what the panel and the editor change (a knob sweep is one step, as are a
voice, new patterns, a scale key and a clear); MIDI control changes from a DAW are not kept, and a new
patch starts afresh.

### The menus

| Layer | Play (one page) | Shape | Deep |
|---|---|---|---|
| Song | Tempo, Density, Evolve, Drift | Harmony (Key, Scale, Motion), Weights (2), Arrange (2) | Entry (Fade in, Delay, Stagger, Period) |
| Pad | Level, Bright, Swell, Type | Sound (Voice, Cutoff), Envelope, Width | FM keys, Formant (2), Vowels |
| Lead | Level, Damping, Decay, Skip | Sound (Voice, Octave, FM index, Idx decay), Strike, Jitter | Lane pan, pitch, index, decay, ratio; Op 3; Ratios (2) |
| Bass | Level, Cutoff, Walk, Skip | Sequence, Arp, Rhythm (2), Sound, Filter, Envelope | Osc 1 (2), Osc 2 (2), Feel |
| Drums | Level, Hits, Mutate, Skip | Kit (Track, Type, Voice, Hits), Groove, Step locks | Pattern, Sound, Sound 2, Mix, Track FX |
| FX | Delay, Reverb, Size, Drive | Delay, Reverb (2), Stutter (2) | Tape, Echo, Auto stutter (2) |
| Setup | Tune, Ctl ch, Speaker, Lights | MIDI, MIDI in, Menus | Audio & start |

(2) is a card of more than four settings, on two pages. Each layer remembers the last page it was on at each depth, and
the **Deep pages** setting (Setup, Menus) can leave Deep out of the FM-1's menus (the editor shows all three
depths either way). Every setting of the editor is on one page here, in the editor's own groups (a test checks that none is missing or twice). On the **Kit** page, **Type**
picks a kind of drum (Kick, Snare, Metal, FM, Tone, Noise, or All) and **Voice** then scrolls only the voices
of that kind.

### The editor, the plug-in and MIDI

- **Web editor** (`web/editor`): every setting, the mixer, the voice library and kit, undo and redo, saving a patch
  to a file. A layer is its Play card, its Shape cards, then its Deep cards in a fold. Rename the patch in the box beside the patch selector (up to 11 letters; saved with the project and
  shown on the FM-1). **Clear patch** is there too. It follows the patch you choose on the panel. It opens at once when it knows the
  FM-1's settings (the FM-1 sends a hash of its table).
- **Your own sounds:** save any layer's sound (or a drum track's) under a name from the editor; it joins the voice list on the panel and in the editor. Sound controls: pad vowels and vibrato, bass wave, filter and a second oscillator, lead op 3 and strike noise, a drum track's tone and crush.
- **Step locks:** hold a step to give it its own machine, pitch, level, chance and sound settings, saved with the patch, in generated patterns too (Lock source, Variety); right-click a step in the editor (SysEx `LOCKS` / `LOCKSET`, protocol 5).
- **Bass patterns:** the bass can be a drone, an arp, a pattern made from the seed, or a pulse, with rate, gate, jitter, velocity and walk. **Autoplay** (Setup) chooses whether the FM-1 runs when it is switched on (off by default: it waits for PLAY).
- **Stutter:** a hold-to-stutter button (SEL + GLO) and Depth, Rate, Build and Vel step, under FX on the panel; Stutter 2 picks the parts that stutter (pad, lead, bass, which drum tracks). A new patch's drums can be placed with Delay and Stagger (Song, Deep, Entry).
- **Scope:** a faint trace of what is selected runs behind the screen: the layer on the Pad, Lead and Bass pages, the track on the drum pages, the whole mix on Song, FX and Setup.
- **CLAP plug-in** (`plugin/`): every setting but the FM-1's own setup is a DAW parameter, and the editor is its fixed 960×640 window, over the
  FM-1's second USB MIDI port ("MIDI 2"), so the browser editor and a DAW can both be connected. See [plugin/README.md](plugin/README.md).
- **MIDI:** notes in on a layer's channel play it, MIDI clock in drives the tempo, and the control channel (16 by
  default) takes CC, NRPN, program change (the patch) and SysEx. Panel changes go out too, including the patch.
  The full protocol, with the patch-name command, is in [docs/REMOTE.md](docs/REMOTE.md).

Hold any button for a second and a card says what it does.

KHR-1 also tells the [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) what its screen
shows, over USB: the page and its knobs, a knob's value as it turns, the patch, the chord as it moves,
and what each button did.

The [manual](https://ancodia.github.io/khr-1/manual/) has the rest.

## Building and testing

KHR-1 is an app on [fm1-base](https://github.com/charlesvestal/fm1-base) (`base/`, a git submodule); clone with
`--recursive`. The toolchain and prerequisites are in [BUILDING.md](BUILDING.md):

```
sh tests/run_tests.sh                                        # the instrument, the app in a simulator, the web builds
./build.sh                                                   # app/build/khr-1.fwsc
python3 base/tools/fm1_install.py app/build/khr-1.fwsc     # install it over USB
```

`tools/gen_screenshots.sh` remakes the docs' screenshots (the FM-1's screen from the simulator, the editor from headless Chromium; see [BUILDING.md](BUILDING.md)).

`app/build/host/khr-1_host SCRIPT OUTDIR` runs the whole app on a computer from a script
(`tests/scenarios/*.amb`), with audio and screenshots coming out. `./build.sh --web` builds the same code for the
browser (the emulator); `web/app/build.sh` builds the engine alone into a web app for phone and desktop.

## Credits

[credits: what KHR-1's sound and ideas come from]. The reverb is Jon Dattorro's plate ("Effect Design,
Part 1", JAES 1997), as in [FoMni-1](https://github.com/charlesvestal/fm1-fomni); the Euclidean
rhythms are Godfried Toussaint's reading of Bjorklund's algorithm. KHR-1 is a fork of
[AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal, built on
[fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). The idea of running
FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/). The mandala is a port of the one on
[dregan.dev](https://dregan.dev). MPL-2.0 (0.9 and earlier: GPL-3.0-only); see [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 are trademarks of their owners. KHR-1 is not affiliated with M-VAVE or
Hügelton Instruments.
