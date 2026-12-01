# AMB-1

AMB-1 turns your M-VAVE FM-1 into a generative ambient machine, inspired by Brian Eno's
*Music for Airports*. Switch it on and it starts playing by itself. You'll hear breathing voices,
soft bells on tape loops of different lengths, a gliding bass and quiet Euclidean percussion, all
through a short echo, a long tape loop and a plate reverb. You don't perform it so much as tend
it: pick a piece and a scale, take notes out, put them back, and let it grow.

![A drawing of the FM-1 running AMB-1, each control labeled with what it does. The Controls section below says the same in words](img/fm1-panel.svg "The FM-1 (a drawing), running AMB-1, each control labeled")

---

## Contents

1. Install
2. Getting started
3. Controls
4. The screen
5. The garden
6. The pieces
7. The pages
8. MIDI
9. Saving
10. Troubleshooting
11. Parameters
12. Credits

---

## 1. Install

To try AMB-1 first, open the [AMB-1 emulator](https://charlesvestal.github.io/fm1-amb/emu/). It runs
the same code in your browser, with sound, and you can play it with a mouse, a touch screen or the
keyboard.

Press **Try without a device** on the editor page and the emulated FM-1 takes the right half of its body, with
the editor's cards in the left half (on a narrow window it is a tile above the cards, folded until you open
it). The editor opens at once, and the emulated FM-1 follows every edit, with sound (turning its own knobs
moves the editor too). With a real FM-1 connected there is no emulator: the page is just the editor. A
setting that comes from the computer shows its name and value on the FM-1's screen for a moment. (A change
of many settings at once, such as a new piece, says nothing.)

To install it, open the [web installer](https://charlesvestal.github.io/fm1-amb/install/) in Chrome
or Edge. Connect the FM-1 with a USB data cable and press Install. Don't unplug it while it's
writing. When it's done, the FM-1 restarts into AMB-1.

To go back to M-VAVE's firmware, use "Back to the stock firmware" at the bottom of the same page.
Download the FM-1 V15 file from the link there, choose it and press the button. M-VAVE's own
updater, M-UPGRADE, works too.

> Installing other firmware is at your own risk. If the FM-1 ever won't start, see
> [Recovering an FM-1 that won't start](#recovering-an-fm-1-that-won-t-start).

<details><summary>Install from the command line</summary>

Download the firmware file (for example `amb-1.0.fwsc`) from the
[releases page](https://github.com/charlesvestal/fm1-amb/releases), get the AMB-1 source from GitHub
(`git clone --recursive https://github.com/charlesvestal/fm1-amb`), install Python 3 with
`pip3 install mido python-rtmidi`, and run:

```
python3 base/tools/fm1_install.py amb-1.0.fwsc
```

</details>

---

## 2. Getting started

AMB-1 starts playing as soon as you switch it on. Try this:

1. **Listen.** The first piece, Garden, is playing in D Dorian, with the pad, bells, bass and a
   soft pulse. Turn MASTER to set the volume.
2. **Try another piece.** Turn PRESETS. Each of the eight pieces has its own key, tempo, sounds
   and amount of movement.
3. **Change the scale.** Press a key whose note is lit to take that note out of the scale, so
   nothing plays it. Press it again to bring it back. Press a key that isn't lit to add its note.
4. **Move on.** Press EDIT, and the pad moves to the next chord at the start of the next bar.
5. **Freeze.** Press REC to hold the chord and let the reverb ring on forever, while the bells and
   pulse go on above it. Press REC again to let it go.
6. **Shape a layer.** Each layer has its own button: ENV for the pad, ARP for the bells, LFO for
   the bass and SEQ for the pulse. FX opens the space, HOME the garden as a whole, and GLO the
   setup. Turn KNOB 1–4 to set the four values at the bottom of the screen. KNOB 1 is always the
   layer's level. Turn SELECT to step through the pages.
7. **Rest.** Press PLAY, and the garden stops growing while its sounds slowly fade out. Press PLAY
   again and it grows back.

Each piece keeps what you change. AMB-1 saves by itself while it rests, or you can press SAVE.

To find out what a button does, hold it for a second to see a card. Let go and nothing happens.

---

## 3. Controls

The drawing at the top shows every control. Here they are in more detail.

| Control | What it does |
|---|---|
| Keys | The keys are the scale, and they light up for the notes in it. Press a key to add its note or take it out. Every octave of a note is the same key. The root always stays, and the scale keeps at least three notes. |
| PLAY | Grows or rests the garden. AMB-1 starts growing by itself when you switch it on. When it rests, the sounds slowly fade out and the reverb rings away. PLAY is lit green while it grows. |
| REC | Freezes the chord. The reverb rings on forever, while the bells and pulse go on dry above it. Press REC again to thaw. It's lit while frozen. |
| EDIT | Moves to the next chord at the start of the next bar, or right away while resting. Hold it and press ENV, ARP, LFO or SEQ to mute that layer, or a drum key to mute that track. GLO held with the same buttons and keys solos instead. |
| HOME | Opens the Song page, for the whole piece. |
| ENV · ARP · LFO · SEQ | Open the layers' pages: Pad, Bells, Bass and Drums. |
| FX · GLO | Open the FX and Setup pages. The lit button shows which page you're on. Hold FX for 2 s for new drum patterns. FX lists its effects (Delay, Reverb, Tape, Echoplex, Glitch): turn SELECT to move the cursor, click SEL to go in, click twice to come back. |
| SELECT | Turns to the previous or next page of the level you are on. To change the tempo from any page, hold HOME and turn SELECT. |
| SEL | Click to go into a page's menu (Pad to Pad voice, Drums to Kit to Drum); click twice to go back up. Hold it and press OCT+ or OCT− to step through every page, or press a drum key (see below). |
| ALGORITHM | Picks the mode: Ionian, Dorian, Phrygian, Lydian, Mixolydian, Aeolian, or pentatonic major or minor. It loads the mode's scale. Once you change the scale with the keys, it's Custom. |
| PRESETS | Picks the piece. For the list, see [The pieces](#s6). |
| KNOB 1–4 | Set the four values on the screen. A few clicks always move one step at a time, and a quick turn speeds up, so half a turn sweeps the whole range. |
| OCT− / OCT+ | Move the bells down or up an octave, up to two either way, from any page. |
| MASTER | Sets the volume. |
| SAVE | Saves all eight pieces. Hold it for 1.5 s to clear the piece (it asks first). |

To find out what a button does, hold it for a second (any button but PLAY), and a card explains it.
A key, a knob or another button puts the card away, and letting go does nothing else.

![SAVE's card over the Pad page: SAVES ALL EIGHT PIECES. KEEP HOLDING: CLEAR THE PIECE](img/screen-help.png "SAVE's card")

---

## 4. The screen

![The screen on the Garden page: Garden, D Dorian, tempo 72; the ring with the chord Dm7 in the middle, the four level bars on the left, the pulse rings on the right; TEMPO 72, EVOLVE 35, MOTION 50, DRIFT 39s](img/screen-garden.png "The Garden page (HOME)")
![The screen on the Pad page of the piece Voices: F Aeolian, tempo 56, the chord Fm7; LEVEL 85, SWELL 70, BRIGHT 67, COLOUR Voices](img/screen-voices.png "Voices, a piece with only the sung pad and a bass")

- The top line shows the piece, its root and its mode. On the right are a slow beat light (a play
  triangle while resting), the tempo (EXT when it follows MIDI clock), a dot when there are unsaved
  changes, and the battery. Messages such as "ADDED F#" and "NEXT CHORD" show here for a moment.
- The battery shows three bars when it's full, and fewer as it runs down. At one bar or none it
  turns red, and it's time to charge. When it's plugged into a computer, it shows a lightning bolt
  instead. While it charges from a wall charger, the bars read high.
- At the top right of the garden, a thin bar fills up on the way to the next chord. While frozen,
  it says "held".
- The ring shows the twelve notes, with C at the top. Notes in the scale are green, the chord's
  notes a deeper green, and the root has an ink ring around it. The chord's name is in the middle.
- Around the ring are the four bell loops, 13, 17, 23 and 29 beats long, from the inside out. Each
  dot is a beat, and the blue ones hold a note. A playhead goes round each loop and glows when it
  rings a bell.
- On the left are the four layers' levels as they sound: pad (green), bells (blue), bass (olive)
  and pulse (dark).
- On the right are the pulse rings, one for each drum track that is on (the thump has 16 steps, the
  closed hat 12, the open hat 7). The hits fade while the pulse sits a few bars out.
- Behind the page runs a faint trace, a scope: the layer on the Pad, Bells and Bass pages, the selected
  track on the drum pages, and the whole mix on Song, FX and Setup. It stands still on a steady note.
- At the bottom are the page's name and twelve dots, one for each page, then its four values, one
  for each knob. Each value has a dial (or, for a switch, its positions). The one you're turning
  lights up.

![The Space page with DELAY TIME lit as it turns, set to 2 bars; DELAY 45, REVERB 65, SIZE 80](img/screen-turning.png "Turning Echo time on the Space page")

---

## 5. The garden

AMB-1 grows four layers from one scale and one chord.

- The **pad** is four breathing voices. Each one swells in, hangs and fades on its own cycle. The
  cycles have different lengths, around 11 to 19 seconds at first, like the tape loops of "2/1".
  Each voice takes its note of the chord as it starts, so the chord forms and dissolves instead of
  sitting still. The pad can be a filtered Rhodes that blooms brighter as it swells, or sung voices.
  Every so often (set by **Drift**), the chord moves to another one in the scale. Voices on notes
  the new chord shares hold to the end of their breath. The others fade out and breathe in again on
  their new notes.
- The **bells** are FM bells, struck softly like a piano slowed to half speed. Four tape loops play
  them, 13, 17, 23 and 29 beats long. Each loop holds a few notes, so the loops slide against each
  other and the melody never quite repeats. Each loop has its own shade of bell, and now and then a
  note rings with its octave.
- The **bass** plays the chord's root, low, soft and gliding, and sometimes leans on the fifth. It can also step: through the chord's tones (Arp), through a line made from the seed, or on the root alone (see Bass patterns below).
- The **pulse** is a kit of up to six drum tracks, each a voice of a machine (kick, snare, metal, FM,
  tone or noise). Each piece starts with a kit of its own: the first is a soft thump tuned to the
  chord's root, a closed hi-hat and an open one. Each track plays its own Euclidean pattern, over its
  own number of sixteenths, so they make polyrhythms. The patterns live: bar by bar they turn, gain or
  lose a hit, move their accent, and now and then play a soft ghost note (**Vary** sets how much).

Then comes the space, after Eno's chain for *Discreet Music*: a short tape echo, a long tape loop
and a plate reverb. The tape loop is up to 5.6 seconds long and has two heads, and each repeat
comes back darker and thinner. The space is most of what you hear. The echo is stereo, and it
changes as it goes. With **Motion** up, its two heads wander across the stereo field and the
repeats fall in changing patterns. Now and then the second head slides to another part of the
loop, bending the repeats a little as it goes.

Two things move over it all:

- A slow tide takes a few minutes to swing between sparse and full. Sparse means fewer bells, a
  darker pad, a quieter pulse and more reverb. **Motion** sets how far it swings, and how far the
  smaller things wander: pitch, pan, the vowel and the echo's heads.
- With **Evolve** up, the layers take rests. The pulse sits out two to four bars, the bass skips
  a chord, or a bell loop goes quiet for one time round.

---

## 6. The pieces

Turn PRESETS to choose one of eight pieces. Each piece is a recipe for the whole garden: the
layers, the sounds, the tempo, key and mode, how busy it is and how far it moves. Each one
remembers how you left it. To start a piece from nothing, see [Clearing a piece](#clear) below.
Tune, MIDI out and Lights are shared by all the pieces.

<a id="clear"></a>
**Naming a piece.** In the editor, type a name (up to 11 letters) in the piece-name box in the top bar.
The FM-1 shows it in its header, and it is saved with the pieces. Empty the box to get the piece's own
name back.

**Clearing a piece.** Hold SAVE for 1.5 s and the screen asks **CLEAR PIECE? EDIT: YES**. Press EDIT to
clear it, or press anything else (SAVE too, a button, a key, a knob), or wait six seconds, and nothing changes. A
cleared piece has the pad, bells and bass at level 0 and no machine on any drum track: silent, ready to
build up with the keys, the voices and the editor. Its key, scale, tempo, FX and name stay. You can undo it.

**Undo and redo.** Hold **EDIT** and press the first white key (F3) to undo, or the second (G3) to
redo. The panel and the editor's changes are kept, a knob's sweep as one step, so are a voice you picked,
new patterns, a scale key and a cleared piece (up to about a hundred steps; a new piece starts afresh).
Control changes from a DAW are not kept, so automation never fills the list.

| Piece | What it is |
|---|---|
| **Garden** | D Dorian, 72: everything, gently. Rhodes. |
| **Departures** | C# Ionian, 60: soft, slowed-piano bells an octave down over a quiet Rhodes, as "1/1". |
| **Voices** | F Aeolian, 56: only the sung voices on unequal loops and a low bass, as "2/1". |
| **Afternoon** | G Lydian, 84: a bright Rhodes, busier bells, a light pulse. |
| **Night Bus** | A Aeolian, 96: the pulse forward, metallic bells, short echoes. |
| **Shoreline** | E pentatonic major, 64: dark, round bells lost in long echoes, as "2/2". |
| **Glass** | Eb pentatonic minor, 76: clangy bells an octave up, dense. |
| **Tides** | Bb Mixolydian, 70: sung voices, the most changeable (Evolve and Motion high). |

---

## 7. The pages

Each layer has its own page and its own button, with four values on KNOB 1–4. KNOB 1 is always
the layer's level. The pages are a menu in two or three levels:

| Page | Pages below it (click SEL) |
|---|---|
| Song | Key & Scale (key, scale, motion), Entry (fade in, drum wait, stagger), Chord weights (2), Rest chance |
| Pad | Pad voice, Envelope, Choir (2), E-piano, Width & Range |
| Bells | Bell voice, Strike, Humanize, Loop pan, pitch, index, decay, ratio, FM ratios (2) |
| Bass | Bass voice, Shape + Send |
| Drums | Kit (Track, Type, Voice, Hits), then Pattern, then Sound, Sound 2 and Mix (the track's, in the words of its machine); Groove |
| FX | A list of effects: Delay, Reverb (2 pages), Tape, Echoplex, Glitch (2 pages) |
| Setup | MIDI, MIDI in, Audio out |

Every setting of the editor is on one page here, in the editor's own groups (a test checks that none is missing or twice). On the **Kit** page, **Type**
picks a kind of drum (Kick, Snare, Metal, FM, Tone, Noise, or All) and **Voice** then scrolls only the voices
of that kind.

Turn SELECT to move along a level (the page's own button takes you to its top). Click **SEL** to go into
the page's menu, and click it twice quickly to go back up. Holding SEL and pressing OCT+ or OCT− still
steps through every page, one after the other.

### HOME: Song

![The Garden page: TEMPO 72, DENSITY 40, EVOLVE 35, DRIFT 39s](img/screen-garden.png "The Garden page")

- **Tempo** goes from 30 to 200. You can also hold HOME and turn SELECT from any page.
- **Density** sets how many notes each loop holds, from none at 0 to five at the top. You'll hear
  the change as each loop comes round.
- **Evolve** sets how restless the garden is. At 0, the loops repeat exactly. Turn it up, and now
  and then a bell note changes or moves as its loop comes round, and the layers take rests.
- **Rest chance** (the page's menu) sets how often a part sits out. **Drums** is the chance, each bar and
  with Evolve, that the drums rest a few bars (15 is as it always was); **Bass** skips a chord; **Bells**
  skips a note.
- **Drop-outs** (the page's menu, saved with the piece) is on top of the rests: each bar there is a
  **Chance** that one of the chosen parts drops out for a **Length** (half a bar up to eight) and comes
  back, the way a player would. **Layers** picks from the pad, bells and bass, **Drum tracks** from the
  six tracks; never more than half of the chosen parts are out at once. **Random** varies the length and
  starts it later on a beat. 0 is off. A layer fades out and in; a drum track plays no hits, and its tails
  ring on. (The editor does not show a dropped part yet.)
- **Motion** (on the Key & Scale page) sets how far the tide swings, and how much the pitch, pan, vowel and echo wander. At
  0, the echo stays put, with one head left and one right.
- **Drift** sets how long a chord lasts before the pad moves on, from 20 seconds to 5 minutes,
  each time a little more or less. Press EDIT to move on now.

### ENV: Pad

![The Pad page: LEVEL 60, SWELL 60, BRIGHT 40, COLOUR Rhodes](img/screen-pad.png "The Pad page")

- **Level** sets the pad's volume.
- **Swell** sets how long the voices breathe, from a few seconds to about half a minute.
- **Bright** opens the pad's filter and brightens the Rhodes. With Voices, it also moves the vowel
  from "oo" to "eh".
- **Colour** picks Rhodes or Voices. Each piece keeps its own.

### ARP: Bells

![The Bells page: LEVEL 65, DENSITY 40, TONE 50, OCTAVE 0](img/screen-bells.png "The Bells page")

- **Level** sets the bells' volume.
- **Tone** goes from round and softly struck to a long metallic clang.
- **Octave** moves the bells up to two octaves down or up. OCT− and OCT+ do the same (on their own;
  with SEL held they change the page, see below).
- **Decay** sets how long the bells ring.

### LFO: Bass

![The Bass page: LEVEL 45, OCTAVE 0, GLIDE 20, FIFTH 35](img/screen-bass.png "The Bass page")

- **Level** sets the bass's volume.
- **Octave** puts the bass one octave down, at home, or one octave up.
- **Glide** sets how slowly the bass slides to its next note, from a quick step to over a second.
- **Fifth** sets how often the bass leans on the fifth, halfway through a chord.

#### Bass patterns

The bass is a drone by default: one note under each chord. SEL on the Bass page opens its menu, and the **Pattern** page there has **Mode**:

- **Drone** is the bass above.
- **Arp** steps through the chord's tones, from the root up. **Arp order** is up, down, up-down or random, and **Range** is how many octaves it covers. It starts again from the new root when the chord changes.
- **Pattern** plays a line made from the seed (16 steps, or **Steps** of them): a Euclidean rhythm (**Density**: how many of the 16 steps play), the root on the one, and the fifth, third, octave, a step of the scale and the low root elsewhere. It follows the chord. New patterns (hold FX) make a new line, and **Vary** turns a note over now and then.
- **Pulse** strikes the root on the same kind of rhythm, now and then an octave up.

**Rhythm** (Pattern and Pulse) has **Density**, **Steps** (the line's length, 1 to 16: 3, 5 or 7 steps play against the bar), **Rotate** (turns the rhythm along the line), **Accent** (how much the line's first step stands out from the others) and **Leap** (0 keeps to the root, 100 leaps about: the fifth, octave, third, a scale step, the low root).

**Rate** is how often it steps: a quarter, an eighth, an eighth triplet (1/8T) or a sixteenth. **Gate** is how long each note lasts; at 100 the notes run together and **Glide** slides from one to the next. **Gate spread** varies the length. **Bass feel** makes the bass less exact: **Timing** (each note up to that many milliseconds late), **Velocity** (each note's level varies) and **Wander** (the chance a note strays: dropped, an octave off, or a neighbour in the scale). The drums' **Swing** moves the odd sixteenths. The bass's MIDI channel (3) sends each note with its length; played from MIDI in, the bass plays your notes, and guided, your note is the root the pattern is built on.

### SEQ: Drums

![The Drums page: LEVEL 40, HITS 35, SWING 50%, HATS 50](img/screen-pulse.png "The Pulse page")

- **Level** sets the drums' volume.
- **Hits** sets how many beats the generated rings play. At 0 the display says **Custom**, and the
  patterns you drew in the editor play as drawn (an empty pattern is silence).
- **Swing** pushes the off sixteenths later, from straight (50%) to a heavy lilt (75%).
- **Vary** sets how much the generated patterns change as they play: each bar a track may turn, gain
  or lose a hit, move its accent or play a soft ghost note. At 0 they hold still. (Hats, the hat
  tone, is set in the editor now.)
- Hold **FX** for 2 s, from any page, for **new patterns**: every track
  that is on gets new steps, hits and a new turn, drawn from what its machine suits (a kick likes the
  long bar, a snare the backbeat, hats a busy ring). It also brings Hits up from 0. Make a pattern you
  like? Keep it: it is saved with the piece.

#### The Kit page and the Drum page

Hold **SEL** and press **OCT+** (or **OCT−**) to step forward (or back) through all the pages, round
and round, as **SELECT** does: from Drums to **Kit** to **Drum** and on to FX. (OCT+ and OCT− on their
own still move the bells' octave.)

- **Kit**: the screen shows the six tracks, one to a row: its number, its machine, its steps (a
  lit bar is a hit, and the playhead runs along) and its level. The row with the bright number is the
  track you are setting up.
  - **Track** picks that track (and plays it once, so you hear it).
  - **Sound** scrolls through a list of drum sounds, shown in words on the screen as you turn it: Off,
    the six machines ("Kick", "Snare", "Metal", "FM", "Tone", "Noise"), then the drums of each piece's
    kit ("Kick - Night Bus", "Metal 2 - Garden"). Each is copied into the track as you reach it, so
    you hear it. Choosing a sound for a track that is off turns it on, with hits to play.
  - **Fullness** is the most hits this track plays, which Hits then scales (at Hits 100, all of them).
  - **Pan** is where the track sits, left to right.
  While a knob is turned, a line at the foot of the screen says what it does.
- **Pattern**: the chosen track's **Steps** (its length, 1 to 16), **Turn** (how far its generated pattern is
  turned), **Chokes** (the track it cuts short) and **MIDI note**. Under it are **Sound** and **Sound 2**, the
  machine's own settings in its own words (Decay and its **Auto**, below the shortest, for the metal tracks that follow
  the hats' tone), and **Mix**: Level, Pan and the reverb and delay sends.

Knobs with a wide range, such as a frequency or a time (the pad's **Cut**, the bells' **Fade**, the
bass's **Release**, a track's **Decay**), move in steps that grow with the value, so a turn crosses
the range in a few dozen clicks and still has fine control at the low end. They read in Hz, ms or s.

#### The step sequencer

On the **Kit** and **Drum** pages the 16 white keys are the 16 steps of the selected track (pick the
track with SEL and a drum key, or the Track knob). The keys that are lit are the steps that play, and
while the garden grows a light runs along them. A press goes **off, hit, accent, off**: a hit is
lit, an accent is shown as a taller bar on the screen. A step past the track's length is dark and
does nothing. Hold SEL and the white keys do nothing; the black keys still add and remove scale notes.

The first press, while the patterns are generated, takes the patterns that are playing into the
drawn ones (for every track) and sets **Hits** to 0: the display says **Custom**, and what you draw is
played as drawn. Raise Hits to go back to generated patterns, or hold FX for new ones. The drawn
patterns are saved with the piece.

#### Step locks

A step can play with a sound of its own. **Hold a step key** for a third of a second and the **Step** pages open, for as long as you hold it. A quick press is still a tap (off, hit, accent).

- **Step**: Machine, the pitch (the machine's own word for it), Level and Chance. **Step 2**: Decay, Colour, Shape and Sweep. **Step 3**: Sweep speed and Tone. SELECT moves between them while you hold. Only what the step's machine has is shown.
- A knob at its lowest place says **Track**: the step plays as the track does. Turn it up and the lock starts a click from the track's own value. Turn it back down to Track to take the lock away.
- Hold several steps and a knob sets them all. With drawn patterns, a lock on a step that is off turns it on, as a lock trig does. A step turned off by tapping loses its locks.
- **Level** is how hard that step hits (instead of a hit's or an accent's). **Chance** is how likely it is to play. A locked pitch also moves the MIDI note the step sends.
- A step with a lock has a dot over it on the Kit page. Locks are saved with the piece, UNDO and REDO cover them, and the editor shows them (right-click a step).
- With generated patterns, holding a step does not turn them into drawn ones. **Locks follow** (the Step locks page under Drums) says where a lock sits: on **Steps**, the lock is on the step and plays on any hit that lands there; on **Hits**, it is on the hit and goes with it when the pattern turns. A rest has no hit to lock then ("NO HIT HERE"). Tapping a step with Hits above 0 draws the patterns, and the locks go to the steps their hits were on.
- **Variety** (the same page) lets the generator give each hit its own pitch (steps of the scale), level, chance and decay, from the seed, so the same seed plays the same. It changes bar by bar with **Vary**. A lock of yours always wins. 0 plays the hits alike.

#### Voices for the pad, bells and bass

Each of the three has a second page, reached the same way (hold SEL, press OCT+ or OCT−): **Pad
voice**, **Bell voice** and **Bass voice**. **Voice** there scrolls through that layer's voice in each of
the eight pieces (the list is on the screen as you turn it) and copies it in (the level stays), so any piece's pad can be the pad of any other.
The other three knobs are the voice's own main settings. The list is the pieces' factory voices, so
it holds still while you play.

#### A new piece comes in gradually

When you switch pieces, the new one does not start at full strength. Over the next several bars (the
**Fade in** setting, 8 bars unless you change it; 0 is straight away) the drums enter one track at a
time, with the kick first, and the bells and bass ease in. The pad already swells in by itself. Fade
in is set in the editor (Song, Piece change) or on the device (Song > Entry); it is yours, not saved with a piece.
Two more settings on the same page place the drums: **Drum wait** is how many bars go by before the
first track enters, and **Stagger** how many bars between one track and the next (0 brings them in
together). Both start on Auto, which follows Fade in as above, and either can be set on its own.

#### SEL and GLO: stutter

Hold **SEL** and press **GLO** and keep both down: every drum track that is on stutters. Each track
repeats its hits inside the step, in halves, thirds or quarters, louder or softer, and each to its
own degree: some barely, some wildly. The longer you hold, the more tracks join and the faster it
gets. Let go of either button and the patterns carry on as they were. The stutter plays while the
garden is growing, and GLO's usual job (the Setup page) is not done.

The stutter has settings of its own, in the editor's Glitch layer (and as parameters in the plug-in):
**Stutter** is the hold itself (the editor's button, a DAW lane, or SEL + GLO: they all set the same
switch, and it is never saved), **Depth** how many of the tracks stutter, **Rate** how finely a hit is
split (Auto goes finer the longer you hold, or always halves, thirds or quarters), **Build-up** how many
steps it takes to reach full depth, and **Velocity step** how much louder or softer each repeat is.

The stutter can be kept to some of the parts. **Glitch 2** (under FX, after Glitch; in the editor, "Stutter on")
has a switch for the **Pad**, the **Bells** and the **Bass**, and the set of **Drum tracks** that
stutter (on the panel a turn takes all or none; in the editor each track has its own button). Out of
the box only the drums stutter, as ever. The bells re-strike their last note in repeats like a drum hit;
the bass and the pad, which hold their notes, are chopped open and shut at the same divisions, so
a drone is re-struck in rolls. Depth, Rate, Build-up and Velocity step apply to them all.

The stutter can also come by itself. **Auto stutter** (under FX, after Glitch 2; in the editor, the Glitch
layer's "Auto stutter" card; it is saved with the piece) switches it on. **Every** is how many bars
apart it is due (1 to 16), **Chance** how often it comes when due (100 is every time; lower is now and
then), **Length** how long it lasts (a sixteenth up to two bars) and **Random** how loose it is: at 0 it
always ends on the bar line, like a fill into the downbeat; higher moves where it starts, by up to that
share of a bar, and varies its length. Holding the stutter yourself works as ever alongside it.

#### Your own sounds

Every sound control of a layer is in the editor, and the sound as it is now can be kept in the FM-1:
in the editor's layer card (Pad, Bells, Bass: the Sound card; Drums: a track's sound card) **My sounds** has
a name box and **Save as new**, **Save over**, **Rename** and **Delete**; pick a saved sound in the list to
put it into the layer. A saved sound is a voice like the pieces' own: it is listed first in the Preset
list and on the panel's Voice knob (SEL + OCT on the layer, or the Voice knob on its Voice page), and
a drum's can be put on any track, with its tone and crush. Up to 32 of each kind, 96 in all. They are
not part of a piece: a piece change leaves them. Saving takes a moment, during which the sound stops.

The sound controls added for this: the pad's **Vowels** (where the colour sweep starts and ends, and a vibrato), the
bass's **Wave** (sine, triangle, saw, square) and **Filter** (cutoff, resonance, how far the note opens it, drive),
the bass's **Osc 1** and **Osc 2** (a second oscillator, off at level 0, with its own wave: sine, triangle, saw, square and the blends between, an octave from -2 to +2, and a detune against the first so the two beat), a **Warp** on each (a square's pulse width, a lean on the other waves) and a **Bass oct** up to +2, so the bass can sit higher in a mix,
the bells' **Op 3** (a third operator and a noise burst on the strike) and, for each drum track, **Track FX**
(a low-pass or high-pass, and crush). They all start where the old sound was.

#### The drum keys: SEL opens, EDIT mutes

The first six black keys (F♯3, G♯3, A♯3, C♯4, D♯4, F♯4) are the six drum tracks.

- Hold **SEL** and press one: the Kit page opens with that track selected and highlighted, ready to set up.
- Hold **EDIT** and press one to **mute** that track ("mute" shows on its row); press it again to bring it back.
- Hold **EDIT** and press **ENV**, **ARP**, **LFO** or **SEQ** to mute the pad, bells, bass or drums as a whole.
- Hold **GLO** and press one of those four buttons or one of the six keys to **solo** it: every other layer (or every other drum track) is muted. Press the same one again and everything is back on. While GLO is held the buttons and keys show what is sounding (lit). A solo is a set of mutes: it is not saved with the piece, and GLO's own Setup page does not open.
  The page stays where it is. EDIT alone (a press and release) is still "next chord on the bar".

The keys play no note while SEL or EDIT is held, and mutes are not saved with the piece. While EDIT is held the
four layer buttons and the six keys show the mutes: **lit** is muted, dark is playing (or a drum track with no machine).

#### USB stems

The FM-1 sends its sound over USB-C as a USB audio input. By default that is the stereo mix. Set **USB audio** to
**Stems** (in the editor, under Device) and it becomes **11 channels**, each part on its own, so your DAW can give
each one a track:

| Channels | Part |
|---|---|
| 1-2 | Pad, left and right |
| 3-4 | Bells, left and right |
| 5 | Bass |
| 6-11 | Drum tracks 1-6, mono, before their pan |

- The stems are **dry**: no reverb or echo, which are shared by every part, so add your own in the DAW. The sum
  of the stems is the mix without them.
- Their level is fixed (the drive, not MASTER), so the MASTER knob only sets the speaker. Mutes and the fade-in
  apply: a muted part is silent on its channels.
- Switching makes the FM-1 drop off USB and come back as a changed device (the MIDI is gone for a second or so).
  The editor reconnects by itself.
- In the editor, **Record** has a **Master / Stems** choice: Stems saves a WAV for each part (pad and bells
  stereo, the rest mono; a track with no machine has none), into a folder you pick. A browser may give fewer than
  11 channels: the editor says so and saves nothing, rather than files that are wrong. Your DAW, using the
  FM-1's own audio device, does not have that limit.

### FX

![The Space page: ECHO 45, ECHO TIME 1 bar, REVERB 65, SIZE 80](img/screen-space.png "The Space page")

- **Delay** sets how much goes to the delay.
- **Reverb** sets how much goes to the plate.
- **Size** sets how long the plate rings, from a room to a long hall, and how many times the echo
  comes back.
- **Drive** is the gentle saturation on the way out.

The effects are a list on the screen. The Delay page's **Time** sets the tape loop's length: a dotted quarter, a half, a dotted half, or 1, 2 or 4
  bars. At slow tempos, it's shortened to fit the loop's 5.6 seconds. The second head repeats at
  three quarters of that. With Motion up, it moves between two thirds, five eighths, a half and
  three eighths.

### GLO: Setup

![The Setup page: TUNE 0, CTL CH 16, SPEAKER On, LIGHTS On](img/screen-setup.png "The Setup page")

- **Tune** fine-tunes AMB-1 by up to 50 cents either way.
- **Control ch** is the MIDI channel the editor and your DAW use to change settings.
- **Speaker** turns the FM-1's own speaker and headphones on or off. Off means the sound goes over
  USB only, and only while a computer has the FM-1; unplugged, the speaker plays again, so the FM-1
  is never left silent. (MIDI out is set from the editor.)
- **Backdrop** (the Audio & start page, in the menu) is the slowly turning mandala behind every screen: *Moving* (the default), *Still* (one picture, and the screen only redraws when something changes) or *Off* (a plain purple ground). It is the player's, not a piece's, and the editor's background follows it.
- **Autoplay** (the Audio & start page, in the menu) is whether the FM-1 starts playing when it is switched on. On is how it has always been; Off waits for PLAY. It is the player's, not a piece's.
- **Lights** has three settings. With On, the keys light the scale, and the unlit buttons glow
  dimly so you can find them on the black FM-1. With Keys, only the keys light. Off turns the
  lights off.

The top right of this page shows how much of the FM-1's time the sound takes (CPU).

---

## 8. MIDI

MIDI comes in over USB and the TRS jack, and goes out over USB.

- A note on the control channel (16 unless you change it in the editor) adds its note to the scale or
  takes it out, like a key.
- **Notes in.** Each layer listens on the channel it sends on: the pad on 1, the bells on 2, the bass
  on 3 and the drums on 10. The first note a layer hears takes it over: its own playing stops (and
  what it would have sent out stays quiet), and about four seconds after the notes end it goes back to
  the garden. A small MIDI IN shows at the top while a layer is taken over. What the notes do is set
  per layer in the editor (Device, MIDI in):
  - **Play** (the default): the layer is a sound module. The pad plays your notes (four voices, each
    one rising and falling like a breath, harder keys louder), the bells strike a bell for each note,
    the bass plays one note at a time with its Glide, and a drum track plays when you send its Note
    (set on the Drum page), at your velocity.
  - **Guide:** the notes steer the garden, which plays on. The notes held on the pad's channel are its
    chord, the notes held on the bells' channel are the notes they pick from, and a note on the bass's
    channel is its root.
  - **Off:** the channel is ignored.
- **Syncing to a DAW.** With Clock in on (the default), AMB-1 follows MIDI clock: it measures the
  tempo from the ticks, and the screen shows it as EXT and the beats a minute (EXT 128). Start,
  Continue and Stop start and stop the garden, and Song Position moves it to the DAW's place (the
  pad's chords and the bells' loops go on from where they were). On Setup, a line at the bottom
  counts what came in (CLK: ticks, starts, continues, stops). In Bitwig, send MIDI clock to the AMB-1
  port (a Generic MIDI Clock Transmitter in Controllers, or Synchronization in the settings) and play
  notes from tracks that send to the same port, on channels 1, 2, 3 and 10. Only one program can use
  the FM-1's MIDI port at a time on Linux, so the DAW takes the first port and the editor (or the
  plug-in, below) the second.
- **Two MIDI ports.** The FM-1 shows two USB MIDI ports. The first ("MIDI 1") is the DAW's: clock,
  notes, and the control changes the panel sends. The second ("MIDI 2") is the editor's: the web editor
  and the AMB-1 plug-in use it, and answer on it, so they work while a DAW holds the first. If a DAW
  opens the second port too, turn it off in the DAW's MIDI settings.
- **The AMB-1 plug-in (CLAP, Linux).** `plugin/` builds `AMB-1.clap` (see plugin/README.md). In
  Bitwig, put one on a track of its own (a group "FM-1" holding it is tidy): every setting is a
  parameter (name "Group · Setting"), so it can be automated, and the knobs follow the FM-1's panel.
  Its window is the editor, connected through the second port. The other tracks are Bitwig's HW
  Instrument devices sending notes to the first port on channels 1 (pad), 2 (bells), 3 (bass) and 10
  (drums), with the stems coming back as audio inputs: Pad 1-2, Bells 3-4, Bass 5, drum tracks 1-6 on
  6-11. The plug-in's "Send to FM-1 on open" parameter, when on, sends the project's saved settings to
  the FM-1 as the project opens (off: the FM-1's own are read). Only one AMB-1 plug-in at a time has
  the FM-1; a second says so.
- MIDI out is on by default. The pad plays on channel 1, the bells on 2, the bass on 3 and the
  pulse on 10. When AMB-1 runs on its own tempo, it also sends clock, start and stop. Turning MIDI
  out off sends all notes off.

### Screen reader

AMB-1 can tell a screen reader what its screen shows. Connect the FM-1 by USB, open
[FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge, and click
Connect. It reads out the page you're on and its knobs, a knob's value as you turn it, the piece
and its key, the notes you add or take out, help cards, every message, and the chord each time
the garden moves on. It says them in words, such as "E flat pentatonic minor" rather than
"Eb Pent min".

The page can speak with its own voice, or pass everything to your own screen reader (VoiceOver,
NVDA, JAWS or TalkBack). Press W to hear the whole screen again: the page, the piece, the battery,
the chord and the scale. The FM-1 stays quiet until the page connects, so a DAW on the same cable
never sees it.

---

## 9. Saving

AMB-1 keeps all eight pieces in the FM-1's memory, each as you left it: the knobs, the scale,
the tempo, the pad's sound and the bells' octave, plus Tune, MIDI out and Lights.

- AMB-1 saves by itself a few seconds after a change, but only while it rests. Writing to the
  memory interrupts the sound for a moment, so it never saves while the garden grows. A dot at the
  top of the screen means there are unsaved changes.
- Press SAVE to save now, whether it's playing or not.
- Hold SAVE for 1.5 s to clear the piece (see below). That isn't saved until the next save, so if you
  switch off before then, your version comes back.

---

## 10. Troubleshooting

To put the FM-1 in update mode, hold REC while you switch it on. If you installed m-bootloader
with the web installer, the installer can reach the FM-1 from there, and holding PLAY instead
opens m-bootloader's recovery menu. Without m-bootloader, REC starts the chip's own update mode,
which only the rescue below can reach.

If a button or knob does the wrong thing, calibrate the panel. Hold OCT− and OCT+ while you switch
the FM-1 on, and the screen asks you to press each button and turn each knob in turn.

If AMB-1 crashes, it shows a red CRASH screen and restarts by itself a few seconds later. The next
start shows RESTARTED AFTER A CRASH and an address (PC ...) for a moment. If you report the
problem, include that address and what you were doing.

If AMB-1 crashes twice in a row while starting, it starts in SAFE MODE instead. There's no sound,
but USB works, so the web installer can reach it. Reinstall AMB-1, or put the stock firmware back
from the same page. Press PLAY to try starting AMB-1 normally again. If even safe mode fails twice,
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
   The FM-1 then starts into its original firmware, and you can install AMB-1 again from there.

The script downloads M-VAVE's FM-1 firmware (V16 and V15) and JieLi's flash loader, and checks them
against known fingerprints. It writes only the firmware area of the memory, never the bootloader or
the FM-1's own settings, and checks everything it writes. Running it again is always safe. If it
fails, copy everything in the Terminal window and
[open an issue](https://github.com/charlesvestal/fm1-amb/issues). If the FM-1 never shows up at all,
Felucca's [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) (a small RP2040 board
wired to the USB lines) can still reach it.

---

## 11. Parameters

The defaults are Garden's; each piece has its own.

| Page | Value | Range | Garden |
|---|---|---|---|
| Song | Tempo | 30–200 | 72 |
| Song | Evolve | 0–100 | 35 |
| Song | Motion | 0–100 | 50 |
| Song | Drift | 20 s – 5:00 | 25 (about 40 s) |
| Pad | Level | 0–100 | 60 |
| Pad | Swell | 0–100 | 60 |
| Pad | Bright | 0–100 | 40 |
| Pad | Colour | Rhodes, Voices | Rhodes |
| Bells | Level | 0–100 | 65 |
| Bells | Density | 0–100 (0 to 5 notes a loop) | 40 |
| Bells | Tone | 0–100 | 50 |
| Bells | Octave | −2 – +2 | 0 |
| Bass | Level | 0–100 | 45 |
| Bass | Octave | −1 – +1 | 0 |
| Bass | Glide | 0–100 (20 ms – 1.2 s) | 20 |
| Bass | Fifth | 0–100 | 35 |
| Drums | Level | 0–100 | 40 |
| Drums | Hits | 0–100 | 35 |
| Drums | Swing | 50%–75% | 50% |
| Drums | Vary | 0–100 | 35 |
| FX | Delay | 0–100 | 45 |
| FX | Delay time | 1/4., 1/2, 1/2., 1 bar, 2 bars, 4 bars | 1 bar |
| FX | Reverb | 0–100 | 65 |
| FX | Size | 0–100 | 80 |
| Setup | Root | C – B | D |
| Setup | Tune | −50 – +50 cents | 0 |
| Setup | Speaker | Off, On | On |
| Setup | Lights | Off, On, Keys | On |
| ALGORITHM | Mode | 8 modes, or Custom | Dorian |

---

### Names

The pages and settings use the standard terms. If you know an older manual: Garden is now **Song**,
Pulse is **Drums**, Space is **FX**, Echo is **Delay**, the pad's Rise and Fall are **Attack** and
**Release**, the bells' Fade is **Index decay** and their Ring is **Decay**, and the editor's Device
layer is **Setup**. A new **Glitch** layer holds the stutter and the effects that will join it.

## 12. Credits

AMB-1 is free software under the Mozilla Public License 2.0. If you share a changed version,
share the source of the files you changed too.

- The idea comes from Brian Eno's generative music: *Music for Airports*' tape loops of unequal
  length, and the echo and tape-delay chain of *Discreet Music*.
- The reverb is Jon Dattorro's plate ("Effect Design, Part 1", JAES 1997), by way of
  [FoMni-1](https://charlesvestal.github.io/fm1-fomni/).
- The Euclidean rhythms are Godfried Toussaint's reading of Bjorklund's algorithm.
- The platform (hardware layer, USB, update loader, installer and storage) is
  [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
  from **Felucca** by Leo Kuroshita, Hügelton Instruments.
- The idea of running FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/).
- The fonts are Barlow Semi Condensed and Terminus (SIL Open Font License).

M-VAVE and FM-1 are trademarks of their owners. AMB-1 is not affiliated with M-VAVE, Brian Eno or
Hügelton Instruments.
