# KHR-1

dregan.dev

KHR-1 turns your M-VAVE FM-1 into a generative ambient machine: a pad, a lead, a bass and quiet
Euclidean drums that compose themselves, through a short echo, a long tape loop and a plate reverb. You
steer it more than you play it: pick a patch and a scale, take notes out, put them back, and let it grow.
Press PLAY when you are ready, or turn on **Autoplay** (Setup) to have it start when it is switched on.

It has grown into a small instrument of its own:

- **Shape every layer.** FM pads with vowels and vibrato, bells, a bass that can be a drone, an arp, a
  pattern or a pulse, and six drum tracks with their own machines, tone, crush, chokes and drop-outs.
  Hold a step to lock its own sound; stutter, undo, solo and mute from the panel.
- **Keep your sounds.** Eight named patches that remember everything, and your own sounds saved on
  the device.
- **Play with others.** MIDI clock in and out, notes in on each layer's channel, every setting on a CC
  or NRPN, USB audio with separate stems for your DAW, and a second MIDI port for the editor.
- **Edit it anywhere.** A browser editor, a CLAP plug-in and an Android app show the same pages as the
  device, and a copy of the firmware runs in the browser to try without an FM-1.

![A drawing of the FM-1 running KHR-1, each control labeled with what it does. The Controls section below says the same in words](img/fm1-panel.svg "The FM-1 (a drawing), running KHR-1, each control labeled")

---

## Contents

1. Install
2. Getting started
3. Controls
4. The screen
5. The universe
6. The patches
7. The pages
8. MIDI
9. Saving
10. Troubleshooting
11. Parameters
12. Credits

---

## 1. Install

To try KHR-1 first, open the [KHR-1 emulator](https://ancodia.github.io/khr-1/emu/). It runs
the same code in your browser, with sound, and you can play it with a mouse, a touch screen or the
keyboard.

Press **Try without a device** on the editor page and the emulated FM-1 takes the right half of its body, with
the editor's cards in the left half (on a narrow window it is a tile above the cards, folded until you open
it). The editor opens at once, and the emulated FM-1 follows every edit, with sound (turning its own knobs
moves the editor too). With a real FM-1 connected there is no emulator: the page is just the editor. A
setting that comes from the computer shows its name and value on the FM-1's screen for a moment. (A change
of many settings at once, such as a new patch, says nothing.)

To install it, open the [web installer](https://ancodia.github.io/khr-1/install/) in Chrome
or Edge. Connect the FM-1 with a USB data cable and press Install. Don't unplug it while it's
writing. When it's done, the FM-1 restarts into KHR-1.

To go back to M-VAVE's firmware, use "Back to the stock firmware" at the bottom of the same page.
Download the FM-1 V15 file from the link there, choose it and press the button. M-VAVE's own
updater, M-UPGRADE, works too.

> Installing other firmware is at your own risk. If the FM-1 ever won't start, see
> [Recovering an FM-1 that won't start](#recovering-an-fm-1-that-won-t-start).

<details><summary>Install from the command line</summary>

Download the firmware file (for example `khr-1-1.0.fwsc`) from the
[releases page](https://github.com/ancodia/khr-1/releases), get the KHR-1 source from GitHub
(`git clone --recursive https://github.com/ancodia/khr-1`), install Python 3 with
`pip3 install mido python-rtmidi`, and run:

```
python3 base/tools/fm1_install.py khr-1-1.0.fwsc
```

</details>

---

## 2. Getting started

Switch it on and press PLAY (or turn on Autoplay in Setup, and it starts by itself). Try this:

1. **Listen.** The first patch, PATCH1, plays in D Dorian, with the pad, the lead, the bass and a
   soft drum kit. Turn MASTER to set the volume.
2. **Try another patch.** Turn PRESETS. Each of the eight patches has its own key, tempo, sounds
   and amount of movement.
3. **Change the scale.** Press a key whose note is lit to take that note out of the scale, so
   nothing plays it. Press it again to bring it back. Press a key that isn't lit to add its note.
4. **Move on.** Press EDIT, and the pad moves to the next chord at the start of the next bar.
5. **Hold.** Press REC to hold the chord and let the reverb ring on forever, while the lead and
   the drums go on above it. Press REC again to release it.
6. **Open a layer.** Each layer has its own button: ENV for the pad, ARP for the lead, LFO for
   the bass and SEQ for the drums. FX opens the effects, HOME the song as a whole, and GLO the
   setup. A layer's button opens its **Play** page: four knobs to turn while it runs. Press the
   same button again for **Shape** (what the layer is), and again for **Deep** (set once), and again
   to come back to Play. Turn SELECT to go round the pages of the depth you are on.
7. **Stop.** Press PLAY, and the universe stops running while its sounds slowly fade out. Press PLAY
   again and it runs again.

Each patch keeps what you change. KHR-1 saves by itself while it is stopped, or you can press SAVE.

To find out what a button does, hold it for a second to see a card. Let go and nothing happens.

---

## 3. Controls

The drawing at the top shows every control. Here they are in more detail.

| Control | What it does |
|---|---|
| Keys | The keys are the scale, and they light up for the notes in it. Press a key to add its note or take it out. Every octave of a note is the same key. The key note always stays, and the scale keeps at least three notes. |
| PLAY | Runs or stops the universe. It waits for PLAY when you switch it on, unless Autoplay is on. When it stops, the sounds slowly fade out and the reverb rings away. PLAY is lit while it runs. |
| REC | Holds the chord. The reverb rings on forever, while the lead and the drums go on dry above it. Press REC again to release. It's lit while held. |
| EDIT | Moves to the next chord at the start of the next bar, or right away while stopped. Hold it and press ENV, ARP, LFO or SEQ to mute that layer, or a drum key to mute that track. GLO held with the same buttons and keys solos instead. |
| HOME · ENV · ARP · LFO · SEQ · FX · GLO | The layers: Song, Pad, Lead, Bass, Drums, FX and Setup. A layer's button opens its Play page from anywhere. Pressed again on the layer, it steps one depth down: Play, Shape, Deep, and round to Play. The lit button shows which layer you're on. Hold FX for 2 s for new drum patterns. |
| SELECT | Turns to the previous or next page of the depth you are on, round and round (on a Play page, to the next layer). To change the tempo from any page, hold HOME and turn SELECT. |
| SEL | Click to go down a depth (Play to Shape to Deep); click twice to go back up. Hold it and press OCT+ or OCT− to step through every page, or press a drum key (see below). |
| ALGORITHM | Picks the mode: Ionian, Dorian, Phrygian, Lydian, Mixolydian, Aeolian, or pentatonic major or minor. It loads the mode's scale. Once you change the scale with the keys, it's Custom. |
| PRESETS | Picks the patch. For the list, see [The patches](#s6). |
| KNOB 1–4 | Set the four values on the screen. A few clicks always move one step at a time, and a quick turn speeds up, so half a turn sweeps the whole range. |
| OCT− / OCT+ | Move the lead down or up an octave, up to two either way, from any page. |
| MASTER | Sets the volume. |
| SAVE | Saves all eight patches. Hold it for 1.5 s to clear the patch (it asks first). |

To find out what a button does, hold it for a second (any button but PLAY), and a card explains it.
A key, a knob or another button puts the card away, and letting go does nothing else.

![SAVE's card over the Pad page: SAVES ALL EIGHT PATCHES. KEEP HOLDING: CLEAR THE PATCH](img/screen-help.png "SAVE's card")

---

## 4. The screen

![The screen on the Song page: PATCH1, D Dorian, tempo 72; the ring with the chord Dm7 in the middle, the four level bars on the left, the drum rings on the right; TEMPO 72, DENSITY 40, EVOLVE 35, DRIFT 39s](img/screen-universe.png "The Song page (HOME)")
![The screen on the Pad page of PATCH3: F Aeolian, tempo 56, the chord Fm7, Type Formant](img/screen-formant.png "PATCH3, a patch with only the formant pad and a bass")

- The top line shows the patch, its key and its mode. On the right are a slow beat light (a play
  triangle while stopped), the tempo (EXT when it follows MIDI clock), a dot when there are unsaved
  changes, and the battery. Messages such as "ADDED F#" and "NEXT CHORD" show here for a moment.
- The battery shows three bars when it's full, and fewer as it runs down. At one bar or none it
  turns red, and it's time to charge. When it's plugged into a computer, it shows a lightning bolt
  instead. While it charges from a wall charger, the bars read high.
- At the top right of the Song page, a thin bar fills up on the way to the next chord. While held,
  it says "held".
- The ring shows the twelve notes, with C at the top. Notes in the scale are lit, the chord's
  notes brighter, and the key note has an ink ring around it. The chord's name is in the middle.
- Around the ring are the four lead lanes, 13, 17, 23 and 29 beats long, from the inside out. Each
  dot is a beat, and the lit ones hold a note. A playhead goes round each lane and glows when it
  plays a note.
- On the left are the four layers' levels as they sound: pad, lead, bass and drums.
- On the right are the drum rings, one for each drum track that is on (the kick has 16 steps, the
  closed hat 12, the open hat 7). The hits fade while the drums sit a few bars out.
- Behind the page runs a faint trace, a scope: the layer on the Pad, Lead and Bass pages, the selected
  track on the drum pages, and the whole mix on Song, FX and Setup. It stands still on a steady note.
- At the bottom are the four values, one for each knob, each with a dial (or, for a switch, its
  positions). The one you're turning lights up. Above them runs a rule: on a Shape or Deep page the page's
  name on its left, and on its right where you are, the layer, the depth and the page's place among
  that depth's pages (BASS - SHAPE 2/5).

![The Shape page of the Pad: Sound, with Voice and Cutoff; PAD - SHAPE 1/3](img/screen-shape.png "A Shape page")
![A Deep page of the Pad: FM keys, with FM index, Idx<Brt, Idx<Swl and 2nd harm; PAD - DEEP 1/4](img/screen-deep.png "A Deep page")

**The start-up screen.** At power-on the screen shows the mandala across its whole face with the name,
KHR-1, in the middle and `dregan.dev` under it, held a second longer than the start needs.

![The start-up screen: the mandala with KHR-1 in the middle](img/screen-splash.png "The start-up screen")

![The FX page with DELAY lit as it turns; DELAY 45, REVERB 65, SIZE 80, DRIVE](img/screen-turning.png "Turning Delay on the FX page")

---

## 5. The universe

[the universe: the idea in a line or two]

KHR-1 runs four layers from one scale and one chord.

- The **pad** is four breathing voices. Each one swells in, hangs and fades on its own cycle. The
  cycles have different lengths, around 11 to 19 seconds at first. Each voice takes its note of the
  chord as it starts, so the chord forms and dissolves instead of sitting still. The pad's **Type** is
  FM keys (a filtered electric-piano sound that blooms brighter as it swells) or Formant (sung vowels).
  Every so often (set by **Drift**), the chord moves to another one in the scale. Voices on notes the
  new chord shares hold to the end of their breath. The others fade out and breathe in again on their
  new notes.
- The **lead** is FM notes, struck softly like a piano slowed to half speed. Four lanes play them,
  13, 17, 23 and 29 beats long. Each lane holds a few notes, so the lanes slide against each other
  and the melody never quite repeats. Each lane has its own shade of sound, and now and then a
  note rings with its octave.
- The **bass** plays the chord's root, low, soft and gliding, and sometimes leans on the fifth. It can also step: through the chord's tones (Arp), through a line made from the seed, or on the root alone (see Bass patterns below).
- The **drums** are a kit of up to six drum tracks, each a voice of a machine (kick, snare, metal, FM,
  tone or noise). Each patch starts with a kit of its own: the first is a soft kick tuned to the
  chord's root, a closed hi-hat and an open one. Each track plays its own Euclidean pattern, over its
  own number of sixteenths, so they make polyrhythms. The patterns live: bar by bar they turn, gain or
  lose a hit, move their accent, and now and then play a soft ghost note (**Mutate** sets how much).

Then comes the space: a short tape echo, a long tape loop and a plate reverb. The tape loop is up
to 5.6 seconds long and has two heads, and each repeat comes back darker and thinner. The space is
most of what you hear. The echo is stereo, and it changes as it goes. With **Motion** up, its two
heads wander across the stereo field and the repeats fall in changing patterns. Now and then the
second head slides to another part of the loop, bending the repeats a little as it goes.

Two things move over it all:

- A slow swell takes a few minutes to swing between sparse and full (its length is **Period**). Sparse means fewer lead notes, a
  darker pad, quieter drums and more reverb. **Motion** sets how far it swings, and how far the
  smaller things wander: pitch, pan, the vowel and the echo's heads.
- With **Evolve** up, the layers skip. The drums sit out two to four bars, the bass skips
  a chord, or a lead lane goes quiet for one time round. Each layer's **Skip** sets how often.

---

## 6. The patches

Turn PRESETS to choose one of eight patches. Each patch is a starting point for the whole universe: the
layers, the sounds, the tempo, key and mode, how busy it is and how far it moves. Each one
remembers how you left it. To start a patch from nothing, see [Clearing a patch](#clear) below.
Tune, MIDI out and Lights are shared by all the patches.

<a id="clear"></a>
**Naming a patch.** In the editor, type a name (up to 11 letters) in the patch-name box in the top bar.
The FM-1 shows it in its header, and it is saved with the patches. Empty the box to get the patch's own
name back.

**Clearing a patch.** Hold SAVE for 1.5 s and the screen asks **CLEAR PATCH? EDIT: YES**. Press EDIT to
clear it, or press anything else (SAVE too, a button, a key, a knob), or wait six seconds, and nothing changes. A
cleared patch has the pad, lead and bass at level 0 and no machine on any drum track: silent, ready to
build up with the keys, the voices and the editor. Its key, scale, tempo, FX and name stay. You can undo it.
The editor's Clear patch does the same, and takes the step locks away too.

**Undo and redo.** Hold **EDIT** and press the first white key (F3) to undo, or the second (G3) to
redo. The panel and the editor's changes are kept, a knob's sweep as one step, so are a voice you picked,
new patterns, a scale key and a cleared patch (up to about a hundred steps; a new patch starts afresh).
Control changes from a DAW are not kept, so automation never fills the list.

| Patch | What it is |
|---|---|
| **PATCH1** | D Dorian, 72: everything, gently. FM keys. |
| **PATCH2** | C# Ionian, 60: a soft lead an octave down over a quiet FM-keys pad. |
| **PATCH3** | F Aeolian, 56: only the formant voices on lanes of unequal length and a low bass. |
| **PATCH4** | G Lydian, 84: bright FM keys, a busier lead, light drums. |
| **PATCH5** | A Aeolian, 96: the drums forward, a metallic lead, short echoes. |
| **PATCH6** | E pentatonic major, 64: a dark, round lead lost in long echoes. |
| **PATCH7** | Eb pentatonic minor, 76: a clangy lead an octave up, dense. |
| **PATCH8** | Bb Mixolydian, 70: formant voices, the most changeable (Evolve and Motion high). |

[patch names: PATCH1 to PATCH8 are placeholders]

---

## 7. The pages

Each layer has its own button and three depths. **Play** is one page of four knobs that you turn while it
runs. **Shape** is the sound of the layer and how its line is built. **Deep** is engine detail you set
once. The same depth means the same kind of setting everywhere, so you always know how far down you are.

| Layer | Play | Shape | Deep |
|---|---|---|---|
| Song (HOME) | Tempo, Density, Evolve, Drift | Harmony (Key, Scale, Motion), Weights (2), Arrange (2) | Entry (Fade in, Delay, Stagger, Period) |
| Pad (ENV) | Level, Bright, Swell, Type | Sound (Voice, Cutoff), Envelope, Width | FM keys, Formant (2), Vowels |
| Lead (ARP) | Level, Damping, Decay, Skip | Sound (Voice, Octave, FM index, Idx decay), Strike, Jitter | Lane pan, pitch, index, decay, ratio; Op 3; Ratios (2) |
| Bass (LFO) | Level, Cutoff, Walk, Skip | Sequence, Arp, Rhythm (2), Sound, Filter, Envelope | Osc 1 (2), Osc 2 (2), Feel |
| Drums (SEQ) | Level, Hits, Mutate, Skip | Kit (Track, Type, Voice, Hits), Groove, Step locks | Pattern, Sound, Sound 2, Mix, Track FX |
| FX | Delay, Reverb, Size, Drive | Delay, Reverb (2), Stutter (2) | Tape, Echo, Auto stutter (2) |
| Setup (GLO) | Tune, Ctl ch, Speaker, Lights | MIDI, MIDI in, Menus | Audio & start |

(2) is a card of more than four settings, on two pages. Pages that are only used for one pad Type or one
bass mode (FM keys, Formant, Vowels; Arp, Rhythm) are always listed, so the count stays the same when you
switch.

**How you move.**

- **A layer's button**, tapped: that layer's Play page, from anywhere. Tapped again on the layer: one depth
  down, Play to Shape to Deep and back to Play.
- **SELECT** goes round the pages of the depth you are on. On a Play page it goes to the next layer.
- **SEL** clicked goes down a depth, and clicked twice goes back up. **SEL + OCT+ or OCT−** steps through every page.
  **SEL + a drum key** opens the Kit page with that track.
- Each layer **remembers** the last page it was on at each depth, so a way back lands where you were.
- Holding a layer's button shows its card, which lists the Play knobs.
- **Deep pages can be left out** of the FM-1's menus (Setup, Menus, **Deep pages**: Off). A layer's button then steps
  Play and Shape only. The editor shows all three, whatever the setting.

Every setting of the editor is on one page here, in the editor's own groups (a test checks that none is missing or twice).
On the **Kit** page, **Type** picks a kind of drum (Kick, Snare, Metal, FM, Tone, Noise, or All) and **Voice** then scrolls
only the voices of that kind.

### HOME: Song

![The Song page: TEMPO 72, DENSITY 40, EVOLVE 35, DRIFT 39s](img/screen-universe.png "The Song page")

Play:

- **Tempo** goes from 30 to 200. You can also hold HOME and turn SELECT from any page.
- **Density** sets how many notes each lane holds, from none at 0 to five at the top. You'll hear
  the change as each lane comes round.
- **Evolve** sets how restless the universe is. At 0, the lanes repeat exactly. Turn it up, and now
  and then a lead note changes or moves as its lane comes round, and the layers skip.
- **Drift** sets how long a chord lasts before the pad moves on, from 20 seconds to 5 minutes,
  each time a little more or less. Press EDIT to move on now.

Shape:

- **Harmony** has **Key**, **Scale** and **Motion**. Motion sets how far the swell swings, and how much the pitch, pan, vowel and echo wander. At
  0, the echo stays put, with one head left and one right.
- **Weights** (two pages) is how likely the chord is to move to each degree of the scale, I to VII.
- **Arrange** is the dropout (saved with the patch), on top of each layer's Skip: each bar there is a
  **Chance** that one of the chosen parts drops out for a **Length** (half a bar up to eight) and comes
  back, the way a player would. **Layers** picks from the pad, lead and bass, **Drums** (drum tracks) from the
  six tracks; never more than half of the chosen parts are out at once. **Random** varies the length and
  starts it later on a beat. 0 is off. A layer fades out and in; a drum track plays no hits, and its tails
  ring on. (The editor does not show a dropped part yet.)

Deep:

- **Entry** is how a new patch comes in (see below): **Fade in**, **Delay** (the bars before the first drum
  track), **Stagger**, and **Period**, how long the long swell takes to turn, in seconds.

### ENV: Pad

![The Pad page: LEVEL 60, BRIGHT 40, SWELL 60, TYPE FM keys](img/screen-pad.png "The Pad page")

Play:

- **Level** sets the pad's volume.
- **Bright** opens the pad's filter and brightens the FM keys. With Formant, it also moves the vowel
  from "oo" to "eh".
- **Swell** sets how long the voices breathe, from a few seconds to about half a minute.
- **Type** picks FM keys or Formant. Each patch keeps its own.

Shape: **Sound** (**Voice**, from the library, and **Cutoff**), **Envelope** (**Length**, **Attack**, **Hold**, **Release**
of each breath) and **Width** (**Width**, and the **Low** and **High** notes the pad plays between).

Deep: **FM keys** (**FM index** and what Bright and Swell add to it, and a second harmonic), **Formant** (two pages:
the three waves, the two formants' sharpness and mix, and the body) and **Vowels** (where the vowel sweep starts and ends, and a vibrato).

### ARP: Lead

![The Lead page: LEVEL 65, DAMPING 50, DECAY, SKIP](img/screen-lead.png "The Lead page")

Play:

- **Level** sets the lead's volume.
- **Damping** goes from round and softly struck to a long metallic clang.
- **Decay** sets how long the lead rings.
- **Skip** is the chance that a lane skips a note.

OCT− and OCT+ move the lead up to two octaves down or up, from any page (on their own;
with SEL held they change the page, see above). The same setting is **Octave** on the Sound page.

Shape: **Sound** (**Voice**, **Octave**, **FM index**, **Idx decay**), **Strike** (the brightness and decay of the first
moment, and the **Attack**) and **Jitter** (**Tilt**: how much longer low notes ring; **Oct %**: the chance a note is joined by
its octave; **Jitter**: how late a note may land).

Deep: **Lane** pages (**pan**, **pitch**, **index**, **decay**, **ratio**, one value for each of the four lanes), **Op 3** (a third
operator and a noise burst on the strike) and **Ratios** (the five ratios the lead chooses between).

### LFO: Bass

![The Bass page: LEVEL 45, CUTOFF, WALK, SKIP](img/screen-bass.png "The Bass page")

Play:

- **Level** sets the bass's volume.
- **Cutoff** is the filter's cutoff: low is dark, 100 is open.
- **Walk** is the chance a note strays: dropped, an octave off, or a neighbour in the scale.
- **Skip** is the chance the bass skips a chord.

Shape: **Sequence**, **Arp**, **Rhythm** (see Bass patterns below), **Sound** (**Voice**, **Octave**: one down, home, or up to two up so the bass
can sit higher in a mix; **Glide**: how slowly the bass slides to its next note, from a quick step to over a second; **Fifth**: how often
the bass leans on the fifth, halfway through a chord), **Filter** (**Resonance**, **Filter env**, **Drive**) and **Envelope** (**Attack**, **Release**, and the **Reverb** send).

Deep: **Osc 1** (the main tone: its **Wave**, **Level**, **Warp**, the **Sub** octave below it and a **Harmonic** octave above), **Osc 2** (a second
oscillator, off at level 0, with its own shape: sine, triangle, saw, square and the blends between, an octave from -2 to +2, a warp and a detune
against the first so the two beat) and **Feel** (**Jitter**: each note up to that many milliseconds late; **Velocity**: each note's level varies).

#### Bass patterns

The bass is a drone by default: one note under each chord. The **Sequence** page (Bass, Shape) has **Mode**:

- **Drone** is the bass above.
- **Arp** steps through the chord's tones, from the root up. **Arp order** is up, down, up-down or random, and **Range** is how many octaves it covers. It starts again from the new root when the chord changes.
- **Pattern** plays a line made from the seed (16 steps, or **Steps** of them): a Euclidean rhythm (**Density**: how many of the 16 steps play), the root on the one, and the fifth, third, octave, a step of the scale and the low root elsewhere. It follows the chord. New patterns (hold FX) make a new line, and **Mutate** turns a note over now and then.
- **Pulse** strikes the root on the same kind of rhythm, now and then an octave up.

**Rhythm** (Pattern and Pulse) has **Density**, **Steps** (the line's length, 1 to 16: 3, 5 or 7 steps play against the bar), **Rotate** (turns the rhythm along the line), **Accent** (how much the line's first step stands out from the others) and **Leap** (0 keeps to the root, 100 leaps about: the fifth, octave, third, a scale step, the low root).

**Rate** is how often it steps: a quarter, an eighth, an eighth triplet (1/8T) or a sixteenth. **Gate** is how long each note lasts; at 100 the notes run together and **Glide** slides from one to the next. **Gate spread** varies the length. **Feel** (Deep) makes the sequenced bass less exact: **Jitter** (each note up to that many milliseconds late) and **Velocity** (each note's level varies); **Walk** (the chance a note strays) is on the Play page. The drums' **Swing** moves the odd sixteenths. The bass's MIDI channel (3) sends each note with its length; played from MIDI in, the bass plays your notes, and guided, your note is the root the pattern is built on.

### SEQ: Drums

![The Drums page: LEVEL 40, HITS 35, MUTATE 35, SKIP 15](img/screen-drums.png "The Drums page")

Play:

- **Level** sets the drums' volume.
- **Hits** sets how many beats the generated rings play. At 0 the display says **Fixed**, and the
  patterns you drew in the editor play as drawn (an empty pattern is silence).
- **Mutate** sets how much the generated patterns change as they play: each bar a track may turn, gain
  or lose a hit, move its accent or play a soft ghost note. At 0 they hold still.
- **Skip** is the chance, each bar and with Evolve, that the drums sit out a few bars (15 is as it always was).

Shape: **Kit** (below), **Groove** (**Swing**, which pushes the off sixteenths later from straight, 50%, to a heavy lilt, 75%; the **Hat tone** of the
tracks set to follow it; the hats' **Choke**) and **Step locks** (below). Deep: the chosen track's **Pattern**, **Sound**, **Sound 2**, **Mix** and
**Track FX** pages.

- Hold **FX** for 2 s, from any page, for **new patterns**: every track
  that is on gets new steps, hits and a new turn, drawn from what its machine suits (a kick likes the
  long bar, a snare the backbeat, hats a busy ring). It also brings Hits up from 0. Make a pattern you
  like? Keep it: it is saved with the patch.

#### The Kit page and the Drum page

The **Kit** page is the Drums layer's first Shape page (the Drums button, pressed again, or SEL, opens it); **Pattern**, **Sound**, **Sound 2**,
**Mix** and **Track FX** are its Deep pages. (OCT+ and OCT− on their own still move the lead's octave.)

- **Kit**: the screen shows the six tracks, one to a row: its number, its machine, its steps (a
  lit bar is a hit, and the playhead runs along) and its level. The row with the bright number is the
  track you are setting up.
  - **Track** picks that track (and plays it once, so you hear it).
  - **Sound** scrolls through a list of drum sounds, shown in words on the screen as you turn it: Off,
    the six machines ("Kick", "Snare", "Metal", "FM", "Tone", "Noise"), then the drums of each patch's
    kit ("Kick - PATCH5", "Metal 2 - PATCH1"). Each is copied into the track as you reach it, so
    you hear it. Choosing a sound for a track that is off turns it on, with hits to play.
  - **Fullness** is the most hits this track plays, which Hits then scales (at Hits 100, all of them).
  - **Pan** is where the track sits, left to right.
  While a knob is turned, a line at the foot of the screen says what it does.
- **Pattern**: the chosen track's **Steps** (its length, 1 to 16), **Turn** (how far its generated pattern is
  turned), **Chokes** (the track it cuts short) and **MIDI note**. Under it are **Sound** and **Sound 2**, the
  machine's own settings in its own words (Decay and its **Auto**, below the shortest, for the metal tracks that follow
  the hats' tone), and **Mix**: Level, Pan and the reverb and delay sends.

Knobs with a wide range, such as a frequency or a time (the pad's **Cutoff**, the lead's **Idx decay**, the
bass's **Release**, a track's **Decay**), move in steps that grow with the value, so a turn crosses
the range in a few dozen clicks and still has fine control at the low end. They read in Hz, ms or s.

#### The step sequencer

On the **Kit** and **Drum** pages the 16 white keys are the 16 steps of the selected track (pick the
track with SEL and a drum key, or the Track knob). The keys that are lit are the steps that play, and
while the universe runs a light runs along them. A press goes **off, hit, accent, off**: a hit is
lit, an accent is shown as a taller bar on the screen. A step past the track's length is dark and
does nothing. Hold SEL and the white keys do nothing; the black keys still add and remove scale notes.

The first press, while the patterns are generated, takes the patterns that are playing into the
fixed ones (for every track) and sets **Hits** to 0: the display says **Fixed**, and what you draw is
played as written. Raise Hits to go back to generated patterns, or hold FX for new ones. The fixed
patterns are saved with the patch.

#### Step locks

A step can play with a sound of its own. **Hold a step key** for a third of a second and the **Step** pages open, for as long as you hold it. A quick press is still a tap (off, hit, accent).

- **Step**: Machine, the pitch (the machine's own word for it), Level and Chance. **Step 2**: Decay, Colour, Shape and Sweep. **Step 3**: Sweep speed and Tone. SELECT moves between them while you hold. Only what the step's machine has is shown.
- A knob at its lowest place says **Track**: the step plays as the track does. Turn it up and the lock starts a click from the track's own value. Turn it back down to Track to take the lock away.
- Hold several steps and a knob sets them all. With fixed patterns, a lock on a step that is off turns it on, as a lock trig does. A step turned off by tapping loses its locks.
- **Level** is how hard that step hits (instead of a hit's or an accent's). **Chance** is how likely it is to play. A locked pitch also moves the MIDI note the step sends.
- A step with a lock has a dot over it on the Kit page. Locks are saved with the patch, UNDO and REDO cover them, and the editor shows them (right-click a step).
- With generated patterns, holding a step does not turn them into fixed ones. **Lock source** (the Step locks page, Drums, Shape) says where a lock sits: on **Steps**, the lock is on the step and plays on any hit that lands there; on **Hits**, it is on the hit and goes with it when the pattern turns. A rest has no hit to lock then ("NO HIT HERE"). Tapping a step with Hits above 0 draws the patterns, and the locks go to the steps their hits were on.
- **Variety** (the same page) lets the generator give each hit its own pitch (steps of the scale), level, chance and decay, from the seed, so the same seed plays the same. It changes bar by bar with **Mutate**. A lock of yours always wins. 0 plays the hits alike.

#### Voices for the pad, lead and bass

Each of the three has a **Voice** knob on its **Sound** page (Shape): press the layer's button again, or hold SEL and press OCT+. **Voice** there scrolls through that layer's voice in each of
the eight patches (the list is on the screen as you turn it) and copies it in (the level stays), so any patch's pad can be the pad of any other.
The other knobs on the page are the sound's own main settings. The list is the patches' factory voices, so
it holds still while you play.

#### A new patch comes in gradually

When you switch patches, the new one does not start at full strength. Over the next several bars (the
**Fade in** setting, 8 bars unless you change it; 0 is straight away) the drums enter one track at a
time, with the kick first, and the lead and bass ease in. The pad already swells in by itself. Fade
in is set in the editor (Song, Entry) or on the device (Song > Deep > Entry); it is yours, not saved with a patch.
Two more settings on the same page place the drums: **Delay** is how many bars go by before the
first track enters, and **Stagger** how many bars between one track and the next (0 brings them in
together). Both start on Auto, which follows Fade in as above, and either can be set on its own.

#### SEL and GLO: stutter

Hold **SEL** and press **GLO** and keep both down: every drum track that is on stutters. Each track
repeats its hits inside the step, in halves, thirds or quarters, louder or softer, and each to its
own degree: some barely, some wildly. The longer you hold, the more tracks join and the faster it
gets. Let go of either button and the patterns carry on as they were. The stutter plays while the
universe is running, and GLO's usual job (the Setup page) is not done.

The stutter has settings of its own, in the editor's FX layer (Stutter) and as parameters in the plug-in:
**Stutter** is the hold itself (the editor's button, a DAW lane, or SEL + GLO: they all set the same
switch, and it is never saved), **Depth** how many of the tracks stutter, **Rate** how finely a hit is
split (Auto goes finer the longer you hold, or always halves, thirds or quarters), **Build** how many
steps it takes to reach full depth, and **Vel step** how much louder or softer each repeat is.

The stutter can be kept to some of the parts. **Stutter 2** (FX, Shape, after Stutter; in the editor, "Stutter on")
has a switch for the **Pad**, the **Lead** and the **Bass**, and the set of **Drum tracks** that
stutter (on the panel a turn takes all or none; in the editor each track has its own button). Out of
the box only the drums stutter, as ever. The lead re-strikes its last note in repeats like a drum hit;
the bass and the pad, which hold their notes, are chopped open and shut at the same divisions, so
a drone is re-struck in rolls. Depth, Rate, Build and Vel step apply to them all.

The stutter can also come by itself. **Auto stutter** (FX, Deep; in the editor, the FX layer's "Auto stutter" card; it is saved with the patch) switches it on. **Every** is how many bars
apart it is due (1 to 16), **Chance** how often it comes when due (100 is every time; lower is now and
then), **Length** how long it lasts (a sixteenth up to two bars) and **Random** how loose it is: at 0 it
always ends on the bar line, like a fill into the downbeat; higher moves where it starts, by up to that
share of a bar, and varies its length. Holding the stutter yourself works as ever alongside it.

#### Your own sounds

Every sound control of a layer is in the editor, and the sound as it is now can be kept in the FM-1:
in the editor's layer card (Pad, Lead, Bass: the Sound card; Drums: a track's sound card) **My sounds** has
a name box and **Save as new**, **Save over**, **Rename** and **Delete**; pick a saved sound in the list to
put it into the layer. A saved sound is a voice like the patches' own: it is listed first in the Preset
list and on the panel's Voice knob (SEL + OCT on the layer, or the Voice knob on its Sound page), and
a drum's can be put on any track, with its tone and crush. Up to 32 of each kind, 96 in all. They are
not part of a patch: a patch change leaves them. Saving takes a moment, during which the sound stops.

The sound controls added for this: the pad's **Vowels** (where the colour sweep starts and ends, and a vibrato), the
bass's **Wave** (sine, triangle, saw, square) and **Filter** (cutoff, resonance, how far the note opens it, drive),
the bass's **Osc 1** and **Osc 2** (a second oscillator, off at level 0, with its own wave: sine, triangle, saw, square and the blends between, an octave from -2 to +2, and a detune against the first so the two beat), a **Warp** on each (a square's pulse width, a lean on the other waves) and a **Bass oct** up to +2, so the bass can sit higher in a mix,
the lead's **Op 3** (a third operator and a noise burst on the strike) and, for each drum track, **Track FX**
(a low-pass or high-pass, and crush). They all start where the old sound was.

#### The drum keys: SEL opens, EDIT mutes

The first six black keys (F♯3, G♯3, A♯3, C♯4, D♯4, F♯4) are the six drum tracks.

- Hold **SEL** and press one: the Kit page opens with that track selected and highlighted, ready to set up.
- Hold **EDIT** and press one to **mute** that track ("mute" shows on its row); press it again to bring it back.
- Hold **EDIT** and press **ENV**, **ARP**, **LFO** or **SEQ** to mute the pad, lead, bass or drums as a whole.
- Hold **GLO** and press one of those four buttons or one of the six keys to **solo** it: every other layer (or every other drum track) is muted. Press the same one again and everything is back on. While GLO is held the buttons and keys show what is sounding (lit). A solo is a set of mutes: it is not saved with the patch, and GLO's own Setup page does not open.
  The page stays where it is. EDIT alone (a press and release) is still "next chord on the bar".

The keys play no note while SEL or EDIT is held, and mutes are not saved with the patch. While EDIT is held the
four layer buttons and the six keys show the mutes: **lit** is muted, dark is playing (or a drum track with no machine).

#### USB stems

The FM-1 sends its sound over USB-C as a USB audio input. By default that is the stereo mix. Set **USB audio** to
**Stems** (in the editor, Setup) and it becomes **11 channels**, each part on its own, so your DAW can give
each one a track:

| Channels | Part |
|---|---|
| 1-2 | Pad, left and right |
| 3-4 | Lead, left and right |
| 5 | Bass |
| 6-11 | Drum tracks 1-6, mono, before their pan |

- The stems are **dry**: no reverb or echo, which are shared by every part, so add your own in the DAW. The sum
  of the stems is the mix without them.
- Their level is fixed (the drive, not MASTER), so the MASTER knob only sets the speaker. Mutes and the fade-in
  apply: a muted part is silent on its channels.
- Switching makes the FM-1 drop off USB and come back as a changed device (the MIDI is gone for a second or so).
  The editor reconnects by itself.
- In the editor, **Record** has a **Master / Stems** choice: Stems saves a WAV for each part (pad and lead
  stereo, the rest mono; a track with no machine has none), into a folder you pick. A browser may give fewer than
  11 channels: the editor says so and saves nothing, rather than files that are wrong. Your DAW, using the
  FM-1's own audio device, does not have that limit.

### FX

![The FX page with DELAY lit as it turns; DELAY 45, REVERB 65, SIZE 80, DRIVE](img/screen-fx.png "The FX page")

Play:

- **Delay** sets how much goes to the delay.
- **Reverb** sets how much goes to the plate.
- **Size** sets how long the plate rings, from a room to a long hall, and how many times the echo
  comes back.
- **Drive** is the gentle saturation on the way out.

Shape: **Delay** (**Time** sets the tape loop's length: a dotted quarter, a half, a dotted half, or 1, 2 or 4
bars; **Feedback**, **Return** and **To verb**), **Reverb** (two pages: **Decay**, **Damping**, **Bandw**, **Modul** and **Return**) and
**Stutter** (two pages, see above). At slow tempos, the loop is shortened to fit its 5.6 seconds. The second head repeats at
three quarters of that. With Motion up, it moves between two thirds, five eighths, a half and
three eighths.

Deep: **Tape** (**Tone**, **Low cut**, **Wow**), **Echo** (a second, short delay: **Feedback**, **Tone**, **Return**) and **Auto stutter** (two pages).

### GLO: Setup

![The Setup page: TUNE 0, CTL CH 16, SPEAKER On, LIGHTS On](img/screen-setup.png "The Setup page")

Play:

- **Tune** fine-tunes KHR-1 by up to 50 cents either way.
- **Ctl ch** is the MIDI channel the editor and your DAW use to change settings.
- **Speaker** turns the FM-1's own speaker and headphones on or off. Off means the sound goes over
  USB only, and only while a computer has the FM-1; unplugged, the speaker plays again, so the FM-1
  is never left silent. (MIDI out is set from the editor.)
- **Lights** has three settings. With On, the keys light the scale, and the unlit buttons glow
  dimly so you can find them on the black FM-1. With Keys, only the keys light. Off turns the
  lights off.

Shape: **MIDI** (**MIDI out**, **CC out**, **Clock in**), **MIDI in** (what each layer does with notes sent to it, see MIDI) and **Menus**
(**Deep pages**: whether the FM-1's layer buttons also step into the Deep pages).

Deep: **Audio & start** has **Autoplay**, **Visual**, **Output** and **USB audio**.

- **Visual** is the slowly turning mandala behind every screen: *Moving* (the default), *Still* (one picture, and the screen only redraws when something changes) or *Off* (a plain purple ground). It is the player's, not a patch's, and the editor's background follows it. (The start-up screen always shows the mandala.)
- **Autoplay** is whether the FM-1 starts running when it is switched on. Off, the default, waits for PLAY; On runs at once. It is the player's, not a patch's.
- **Output** and **USB audio** are the same settings as Speaker and the stems (see USB stems).

The top right of the Setup page shows how much of the FM-1's time the sound takes (CPU).

---

## 8. MIDI

MIDI comes in over USB and the TRS jack, and goes out over USB.

- A note on the control channel (16 unless you change it in the editor) adds its note to the scale or
  takes it out, like a key.
- **Notes in.** Each layer listens on the channel it sends on: the pad on 1, the lead on 2, the bass
  on 3 and the drums on 10. The first note a layer hears takes it over: its own playing stops (and
  what it would have sent out stays quiet), and about four seconds after the notes end it goes back to
  the universe. A small MIDI IN shows at the top while a layer is taken over. What the notes do is set
  per layer in the editor (Setup, MIDI in):
  - **Play** (the default): the layer is a sound module. The pad plays your notes (four voices, each
    one rising and falling like a breath, harder keys louder), the lead strikes a note for each note,
    the bass plays one note at a time with its Glide, and a drum track plays when you send its Note
    (set on the Drum page), at your velocity.
  - **Follow:** the notes steer the universe, which plays on. The notes held on the pad's channel are its
    chord, the notes held on the lead's channel are the notes it picks from, and a note on the bass's
    channel is its root.
  - **Off:** the channel is ignored.
- **Syncing to a DAW.** With Clock in on (the default), KHR-1 follows MIDI clock: it measures the
  tempo from the ticks, and the screen shows it as EXT and the beats a minute (EXT 128). Start,
  Continue and Stop start and stop the universe, and Song Position moves it to the DAW's place (the
  pad's chords and the lead's lanes go on from where they were). On Setup, a line at the bottom
  counts what came in (CLK: ticks, starts, continues, stops). In Bitwig, send MIDI clock to the KHR-1
  port (a Generic MIDI Clock Transmitter in Controllers, or Synchronization in the settings) and play
  notes from tracks that send to the same port, on channels 1, 2, 3 and 10. Only one program can use
  the FM-1's MIDI port at a time on Linux, so the DAW takes the first port and the editor (or the
  plug-in, below) the second.
- **Two MIDI ports.** The FM-1 shows two USB MIDI ports. The first ("MIDI 1") is the DAW's: clock,
  notes, and the control changes the panel sends. The second ("MIDI 2") is the editor's: the web editor
  and the KHR-1 plug-in use it, and answer on it, so they work while a DAW holds the first. If a DAW
  opens the second port too, turn it off in the DAW's MIDI settings.
- **The KHR-1 plug-in (CLAP, Linux).** `plugin/` builds `KHR-1.clap` (see plugin/README.md). In
  Bitwig, put one on a track of its own (a group "FM-1" holding it is tidy): every setting is a
  parameter (name "Group · Setting"), so it can be automated, and the knobs follow the FM-1's panel.
  Its window is the editor, connected through the second port. The other tracks are Bitwig's HW
  Instrument devices sending notes to the first port on channels 1 (pad), 2 (lead), 3 (bass) and 10
  (drums), with the stems coming back as audio inputs: Pad 1-2, Lead 3-4, Bass 5, drum tracks 1-6 on
  6-11. The plug-in's "Send to FM-1 on open" parameter, when on, sends the project's saved settings to
  the FM-1 as the project opens (off: the FM-1's own are read). Only one KHR-1 plug-in at a time has
  the FM-1; a second says so.
- MIDI out is on by default. The pad plays on channel 1, the lead on 2, the bass on 3 and the
  drums on 10. When KHR-1 runs on its own tempo, it also sends clock, start and stop. Turning MIDI
  out off sends all notes off.

### Screen reader

KHR-1 can tell a screen reader what its screen shows. Connect the FM-1 by USB, open
[FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge, and click
Connect. It reads out the page you're on and its knobs, a knob's value as you turn it, the patch
and its key, the notes you add or take out, help cards, every message, and the chord each time
the universe moves on. It says them in words, such as "E flat pentatonic minor" rather than
"Eb Pent min".

The page can speak with its own voice, or pass everything to your own screen reader (VoiceOver,
NVDA, JAWS or TalkBack). Press W to hear the whole screen again: the page, the patch, the battery,
the chord and the scale. The FM-1 stays quiet until the page connects, so a DAW on the same cable
never sees it.

---

## 9. Saving

KHR-1 keeps all eight patches in the FM-1's memory, each as you left it: the knobs, the scale,
the tempo, the pad's sound and the lead's octave, plus Tune, MIDI out and Lights.

- KHR-1 saves by itself a few seconds after a change, but only while it is stopped. Writing to the
  memory interrupts the sound for a moment, so it never saves while the universe runs. A dot at the
  top of the screen means there are unsaved changes.
- Press SAVE to save now, whether it's playing or not.
- Hold SAVE for 1.5 s to clear the patch (see below). That isn't saved until the next save, so if you
  switch off before then, your version comes back.

---

## 10. Troubleshooting

To put the FM-1 in update mode, hold REC while you switch it on. If you installed m-bootloader
with the web installer, the installer can reach the FM-1 from there, and holding PLAY instead
opens m-bootloader's recovery menu. Without m-bootloader, REC starts the chip's own update mode,
which only the rescue below can reach.

If a button or knob does the wrong thing, calibrate the panel. Hold OCT− and OCT+ while you switch
the FM-1 on, and the screen asks you to press each button and turn each knob in turn.

If KHR-1 crashes, it shows a red CRASH screen and restarts by itself a few seconds later. The next
start shows RESTARTED AFTER A CRASH and an address (PC ...) for a moment. If you report the
problem, include that address and what you were doing.

If KHR-1 crashes twice in a row while starting, it starts in SAFE MODE instead. There's no sound,
but USB works, so the web installer can reach it. Reinstall KHR-1, or put the stock firmware back
from the same page. Press PLAY to try starting KHR-1 normally again. If even safe mode fails twice,
the FM-1 drops into the chip's own update mode, and only the rescue below can reach it.

### Recovering an FM-1 that won't start

An FM-1 in the chip's own update mode shows a blank screen, and neither the web installer nor
M-VAVE's updater can see it. A script can put M-VAVE's firmware back, on a Mac, with the USB cable
you already have.

Open Terminal, paste this line and press Return:

```
bash -c "$(curl -fsSL https://raw.githubusercontent.com/hugelton/felucca-bsp/main/tools/fm1_rescue.sh)"
```

1. If a window asks to install the command line developer tools, click Install. When it has
   finished, paste the line again.
2. If it asks for a password, type your Mac password (nothing shows as you type) and press Return.
3. When it says it's waiting, plug the FM-1 in and switch it on. If it starts normally instead,
   switch it off, then hold REC while you switch it back on. The script catches it, checks the chip,
   saves a backup of the FM-1's memory in the `fm1-rescue` folder in your home folder, and asks
   before it writes anything.
4. Type **yes** and press Return. Don't unplug anything until it says it's restarting the FM-1.
   The FM-1 then starts into its original firmware, and you can install KHR-1 again from there.

The script downloads M-VAVE's FM-1 firmware (V16 and V15) and JieLi's flash loader, and checks them
against known fingerprints. It writes only the firmware area of the memory, never the bootloader or
the FM-1's own settings, and checks everything it writes. Running it again is always safe. If it
fails, copy everything in the Terminal window and
[open an issue](https://github.com/ancodia/khr-1/issues). If the FM-1 never shows up at all,
Felucca's [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) (a small RP2040 board
wired to the USB lines) can still reach it.

---

## 11. Parameters

The defaults are PATCH1's; each patch has its own.

| Layer | Value | Range | PATCH1 |
|---|---|---|---|
| Song | Tempo | 30–200 | 72 |
| Song | Density | 0–100 | 40 |
| Song | Evolve | 0–100 | 35 |
| Song | Drift | 20 s – 5:00 | 25 (about 40 s) |
| Song | Motion | 0–100 | 50 |
| Pad | Level | 0–100 | 60 |
| Pad | Bright | 0–100 | 40 |
| Pad | Swell | 0–100 | 60 |
| Pad | Type | FM keys, Formant | FM keys |
| Lead | Level | 0–100 | 65 |
| Lead | Damping | 0–100 | 50 |
| Lead | Decay | 0–100 | |
| Lead | Octave | −2 – +2 | 0 |
| Lead | Skip | 0–100 | 15 |
| Bass | Level | 0–100 | 45 |
| Bass | Cutoff | 0–100 | 100 |
| Bass | Walk | 0–100 | 0 |
| Bass | Skip | 0–100 | 30 |
| Bass | Octave | −1 – +2 | 0 |
| Bass | Glide | 0–100 (20 ms – 1.2 s) | 20 |
| Bass | Fifth | 0–100 | 35 |
| Drums | Level | 0–100 | 40 |
| Drums | Hits | 0–100 | 35 |
| Drums | Mutate | 0–100 | 35 |
| Drums | Skip | 0–100 | 15 |
| Drums | Swing | 50%–75% | 50% |
| FX | Delay | 0–100 | 45 |
| FX | Delay time | 1/4., 1/2, 1/2., 1 bar, 2 bars, 4 bars | 1 bar |
| FX | Reverb | 0–100 | 65 |
| FX | Size | 0–100 | 80 |
| Song | Key | C – B | D |
| Setup | Tune | −50 – +50 cents | 0 |
| Setup | Speaker | Off, On | On |
| Setup | Lights | Off, On, Keys | On |
| Setup | Deep pages | Off, On | On |
| ALGORITHM | Mode | 8 modes, or Custom | Dorian |

The full list, with each setting's number, range and default, is in [REMOTE.md](REMOTE.md).

---

### Names

KHR-1 is the new name of AMB-1, and its words changed with it. If you know the older manual: the **garden** is the
**universe**, **pieces** are **patches** (the eight starting ones are PATCH1 to PATCH8), **freezing** is **Hold**, **growing** and **resting** are
running and stopped, the **bells** are the **Lead** and their **loops** are **lanes**, **Guide** is **Follow**, **Backdrop** is **Visual**,
**Rest chance** is each layer's **Skip**, **Arc time** is **Period**, **Wander** is **Walk**, **Vary** is **Mutate**, **Humanize** is **Jitter**,
**Drawn** and **Custom** patterns are **Fixed**, the Rhodes is **FM keys** and the sung voices are **Formant**, and the **Glitch** layer is
**Stutter**, under FX. Pages are now in three depths (Play, Shape, Deep). Patches saved by AMB-1 on the FM-1, and AMB-1's `.amb1.json` files, are not
read by KHR-1.

## 12. Credits

KHR-1 is free software under the Mozilla Public License 2.0. If you share a changed version,
share the source of the files you changed too. It is a fork of AMB-1 by Charles Vestal
([fm1-amb](https://github.com/charlesvestal/fm1-amb)).

- [credits: what KHR-1's sound and ideas come from]
- The reverb is Jon Dattorro's plate ("Effect Design, Part 1", JAES 1997), by way of
  [FoMni-1](https://charlesvestal.github.io/fm1-fomni/).
- The Euclidean rhythms are Godfried Toussaint's reading of Bjorklund's algorithm.
- The platform (hardware layer, USB, update loader, installer and storage) is
  [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
  from **Felucca** by Leo Kuroshita, Hügelton Instruments.
- The idea of running FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/).
- The mandala is a port of the one on [dregan.dev](https://dregan.dev).
- The fonts are Barlow Semi Condensed and Terminus (SIL Open Font License).

M-VAVE and FM-1 are trademarks of their owners. KHR-1 is not affiliated with M-VAVE or
Hügelton Instruments.
