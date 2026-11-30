// SPDX-License-Identifier: MPL-2.0
// How the editor presents the settings: by layer, in cards that say what they do, with units a person can read.
// Keyed by the setting's NAME (the device's own table); a setting not placed here still shows, under "Other".

const NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
const MODES = ["Ionian", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Aeolian", "Major pentatonic", "Minor pentatonic"];
const ETIMES = ["Dotted quarter", "Half note", "Dotted half", "1 bar", "2 bars", "4 bars"];
const n1 = (x, d = 1) => (Math.round(x * 10 ** d) / 10 ** d).toString();
const secs = (ms) => (ms >= 1000 ? n1(ms / 1000, 1) + " s" : Math.round(ms) + " ms");

// A formatter turns a setting's number into text. `opts` (for a select) lists the choices.
export const FMT = {
  raw: (v) => String(v),
  sec: (v) => v + " s",
  pct: (v) => v + "%",
  x100: (v) => n1(v / 100, 2),
  x10: (v) => n1(v / 10, 1),
  ms: (v) => secs(v),
  s10: (v) => n1(v / 10, 1) + " s",
  hz: (v) => (v >= 1000 ? n1(v / 1000, 2) + " kHz" : v + " Hz"),
  pan: (v) => (v === 0 ? "Centre" : v < 0 ? "L " + -v : "R " + v),
  note: (v) => NOTES[((v % 12) + 12) % 12] + (Math.floor(v / 12) - 1),
  cents: (v) => (v > 0 ? "+" : "") + v + " cents",
  oct: (v) => (v > 0 ? "+" : "") + v + (Math.abs(v) === 1 ? " octave" : " octaves"),
  ratio: (v) => "×" + n1(v / 100, 2),
  shift: (v) => (v > 0 ? "+" : "") + v + (Math.abs(v) === 1 ? " step" : " steps"),
  strike: (v) => n1(v / 10, 1) + " ms",
  human: (v) => Math.round((v * 10) / 44.1) + " ms",
  drop: (v) => "×" + n1(v / 10, 1),
  wow: (v) => n1(v / 10, 1) + "%",
  swing: (v) => 50 + Math.floor(v / 4) + "%",
  tilt: (v) => n1(v / 1000, 3) + " s/st",
  plate: (v) => n1(v / 1000, 3),
  root: (v) => NOTES[v % 12],
  mode: (v) => MODES[v] ?? v,
  etime: (v) => ETIMES[v] ?? v,
  drift: (v) => { const s = Math.round(20 * 2 ** (v * 0.039069)); return s < 60 ? s + " s" : Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0"); },
  bpm: (v) => v + " BPM",
  semi: (v) => (v > 0 ? "+" : "") + v + " cents",
  onoff: (v) => (v ? "On" : "Off"),
  bars: (v) => (v ? v + (v === 1 ? " bar" : " bars") : "Off"),
  tone: (v) => (v ? "Voices" : "Rhodes"),
  chan: (v) => "Ch " + v,
  semi60: (v) => (v - 60 > 0 ? "+" : "") + (v - 60) + " semitones",
  ratio4: (v) => "×" + n1(0.5 + v * 0.04, 2),
  bursts: (v) => (v > 66 ? "3 bursts" : v > 33 ? "2 bursts" : "1 burst"),
  chokes: (v) => (v ? "Track " + v : "Nothing"),
  playin: (v) => ["Off", "Play", "Guide"][v] ?? v,
  drumin: (v) => (v ? "Play" : "Off"),
  strate: (v) => ["Auto", "1/2", "1/3", "1/4"][v] ?? v,
  steps: (v) => (v === 0 ? "At once" : v + (v === 1 ? " step" : " steps")),
};
// The settings whose choice is a short list, drawn as a select (not a slider): [fmt, values]
export const CHOICE = { strate: ["Auto", "1/2", "1/3", "1/4"], playin: ["Off", "Play", "Guide"], drumin: ["Off", "Play"], mode: MODES, root: NOTES, etime: ETIMES, chokes: ["Nothing", "Track 1", "Track 2", "Track 3", "Track 4", "Track 5", "Track 6"] };
// "Auto" (follow Size) is the setting's lowest value
export const AUTO = new Set(["Echo fb", "Plate dec"]);

// The drum kit's settings: "T1 machine" .. "T6 gen turn" (kit.js draws them, as a step grid and a sound card)
export const KIT_FIELDS = ["machine", "pitch", "follow", "decay", "sweep", "sweep t", "colour", "shape", "tone", "level", "pan", "reverb", "echo",
  "chokes", "note", "hits lo", "hits hi", "acc lo", "acc hi", "steps", "gen hits", "gen turn"];
export const KIT_NAMES = ["Drum mode", "Drum seed", ...[1, 2, 3, 4, 5, 6].map((t) => `T${t} mute`), ...[1, 2, 3, 4, 5, 6].flatMap((t) => KIT_FIELDS.map((f) => `T${t} ${f}`))];

// c(name, label, fmt, help)
const c = (n, l, f, h, o) => ({ n, l, f, h, o });
export const LAYERS = [
  { id: "song", name: "Song", icon: "song", blurb: "The piece's key, speed and how much happens.", cards: [
    { t: "Key & speed", h: "What notes the piece uses and how fast it moves.", c: [
      c("Tempo", "Tempo", "bpm", "The speed of the pulse and of the echo timing."),
      c("Root", "Key", "root", "The home note of the scale."),
      c("Mode", "Scale", "mode", "Which notes the chords and bells choose from. Changes the mood.")] },
    { t: "How much happens", h: "How busy and how changing the piece is.", c: [
      c("Density", "Density", "pct", "How many notes the generative parts play."),
      c("Evolve", "Evolve", "pct", "How often the chords and patterns change."),
      c("Drift", "Drift time", "drift", "How slowly the piece wanders. Longer is calmer."),
      c("Motion", "Motion", "pct", "How much the sounds move around in the stereo field.")] },
    { t: "Switching pieces", h: "How a new piece starts when you change pieces on the FM-1.", c: [
      c("Fade in", "Fade in", "bars", "The new piece comes in gradually over this many bars: the drums enter one track at a time, the bells and bass ease in. 0 is straight away. Not saved with a piece: it is yours.")] },
    { t: "Chord moves", h: "How likely the chord is to move to each step of the scale. Higher means more often.", c:
      ["I", "II", "III", "IV", "V", "VI", "VII"].map((r, i) => c("Move " + r, r, "x10", "")) , bars: true },
    { t: "Rests", h: "How often a part sits a chord out. Rests give the music room.", c: [
      c("Bass rest", "Bass rests", "pct", "The chance the bass skips a chord."),
      c("Loop rest", "Bell rests", "pct", "The chance the bell loops skip a note."),
      c("Arc time", "Arc length", "sec", "How long the long swell of the piece takes to turn, in seconds.")] },
  ] },
  { id: "pad", name: "Pad", icon: "pad", blurb: "The slow chords.", cards: [
    { t: "Level & sound", h: "How loud the pad is and what kind of sound it makes.", voice: 0, c: [
      c("Pad", "Level", "raw", "Pad volume."),
      c("Pad tone", "Sound", "tone", "Voices is a choir-like sound. Rhodes is an electric piano.", { toggle: true }),
      c("Bright", "Brightness", "raw", "Opens the pad's filter. More is brighter."),
      c("Swell", "Swell", "raw", "How long each chord takes to swell up.")] },
    { t: "Breath shape", h: "Each chord breathes in and out. This is the shape of one breath.", env: true, c: [
      c("Pad breath", "Length", "s10", "How long one breath lasts."),
      c("Pad rise", "Rise", "pct", "How far through the breath it is fully up."),
      c("Pad hang", "Hold until", "pct", "Where it starts to fall."),
      c("Pad fall", "Gone by", "pct", "Where it has fully faded.")] },
    { t: "Voices tone", h: "The choir-like sound.", only: "voices", c: [
      c("Wave tri", "Soft (triangle)", "pct", "Rounded, mellow voices."),
      c("Wave saw", "Buzzy (saw)", "pct", "Edgy, bright voices."),
      c("Wave sine", "Pure (sine)", "pct", "Plain tones."),
      c("Formant Q1", "Vowel 1 focus", "x100", "How sharply the first vowel sound is picked out."),
      c("Formant Q2", "Vowel 2 focus", "x100", "How sharply the second vowel sound is picked out."),
      c("Formant 2", "Vowel 2 amount", "pct", "How much of the second vowel sound is mixed in."),
      c("Pad body", "Body", "pct", "Warmth. Adds low weight to the voices.")] },
    { t: "Rhodes tone", h: "The electric piano sound.", only: "rhodes", c: [
      c("Rhodes idx", "Bell amount", "x100", "How much metallic bark the keys have at rest."),
      c("Rhodes br", "With Brightness", "x100", "How much the Brightness setting adds bark."),
      c("Rhodes sw", "With breath", "x100", "How much bark comes with each breath."),
      c("Rhodes 2nd", "Upper tone", "pct", "A second, higher tone that adds sparkle.")] },
    { t: "Filter & stereo", h: "Darkness and width.", c: [
      c("Pad cut", "Filter cutoff", "hz", "Darkens the whole pad. Lower is darker."),
      c("Pad spread", "Stereo width", "pct", "How far the four voices are spread left and right.")] },
    { t: "Range", h: "The lowest and highest notes the pad plays.", c: [
      c("Pad low", "Lowest note", "note", ""),
      c("Pad high", "Highest note", "note", "")] },
  ] },
  { id: "bells", name: "Bells", icon: "bells", blurb: "The sparkling notes that ring and fade.", cards: [
    { t: "Level & pitch", h: "How loud the bells are and how high they sit.", voice: 1, c: [
      c("Bells", "Level", "raw", "Bell volume."),
      c("Bell tone", "Softness", "raw", "Low is glassy and bright. High is soft and round."),
      c("Bell oct", "Octave", "oct", "Moves all the bells up or down.")] },
    { t: "The strike", h: "How the bell is hit: its brightness at the start, and how fast that fades.", c: [
      c("Bell idx", "Brightness at rest", "x100", "How bright the bell is once it has settled."),
      c("Bell idx+", "Brightness at strike", "x10", "How much brighter it is in the first moment."),
      c("Bell fade", "Bright fade (min)", "ms", "The shortest time the brightness takes to fade."),
      c("Bell fade+", "Bright fade (extra)", "ms", "More fade time, added for soft bells."),
      c("Strike", "Attack (sharp)", "strike", "The speed of the hit on a sharp bell."),
      c("Strike+", "Attack (soft extra)", "strike", "Extra attack time on soft bells.")] },
    { t: "Ring", h: "How long the bells ring.", c: [
      c("Bell ring", "Ring time", "s10", "How long a middle bell rings."),
      c("Bell tilt", "High bells ring", "tilt", "Higher bells ring shorter if this is more.")] },
    { t: "Feel", h: "Small human touches.", c: [
      c("Bell 8ve", "Octave doubling", "pct", "The chance a bell is joined by one an octave up."),
      c("Humanize", "Looseness", "human", "How late a bell may land, so they don't line up.")] },
    { t: "The four loops", h: "The bells play in four loops of different lengths. Each loop has its own place and tone.", loops: true, c: [] },
    { t: "Bell colour (FM ratios)", h: "The five tuning ratios the bells choose between. 1.00 is plain; others are metallic or hollow.", c:
      [1, 2, 3, 4, 5].map((i) => c("Ratio " + i, "Colour " + i, "ratio", "")) },
  ] },
  { id: "bass", name: "Bass", icon: "bass", blurb: "The low note under each chord.", cards: [
    { t: "Level & movement", h: "How loud the bass is and how it moves.", voice: 2, c: [
      c("Bass", "Level", "raw", "Bass volume."),
      c("Bass oct", "Octave", "oct", "Moves the bass up or down."),
      c("Glide", "Glide", "raw", "How slowly it slides between notes."),
      c("Fifth", "Fifth chance", "pct", "How often it plays the fifth instead of the root.")] },
    { t: "Tone", h: "The mix of the three parts of the bass sound.", c: [
      c("Bass sine", "Main tone", "pct", "The core of the bass."),
      c("Bass sub", "Sub", "pct", "An octave below, for weight."),
      c("Bass 2nd", "Overtone", "pct", "A touch of upper tone, so it can be heard on small speakers.")] },
    { t: "Envelope", h: "How each note rises and dies.", c: [
      c("Bass atk", "Fade in", "ms", "How long it takes to come up."),
      c("Bass rel", "Fade out", "ms", "How long it takes to die away.")] },
    { t: "Send", h: "", c: [c("Bass verb", "Reverb", "pct", "How much of the bass goes to the reverb.")] },
  ] },
  { id: "pulse", name: "Pulse", icon: "pulse", blurb: "The drums: a kit of six tracks.", cards: [
    { t: "Pattern", h: "How the kick and hats are placed.", c: [
      c("Pulse", "Level", "raw", "Drum volume."),
      c("Hits", "Hits", "raw", "How full the generated patterns are. 0 plays the patterns you draw (custom)."),
      c("Drum vary", "Vary", "pct", "How much the generated patterns change bar by bar: a turn, a hit more or less, a moved accent, a soft ghost note. 0 holds still."),
      c("Swing", "Swing", "swing", "How late the off-beats land."),
      c("Hats", "Hat brightness", "raw", "Opens the hats' tone and length (on tracks set to follow it)."),
      c("Hat choke", "Choke time", "ms", "How fast a hit cuts the track it is set to cut short.")] },
    { t: "Drum kit", h: "Six tracks, each a drum voice you choose. Draw patterns, or let the device make them.", kit: true, c: [] },
  ] },
  { id: "space", name: "Space", icon: "space", blurb: "Echo, reverb and the final polish.", cards: [
    { t: "Echo", h: "The tempo-timed repeats.", c: [
      c("Echo", "Amount", "raw", "How much echo is mixed in."),
      c("Echo time", "Time", "etime", "The length of the delay."),
      c("Echo fb", "Repeats", "pct", "How many times it repeats.", { auto: true }),
      c("Echo ret", "Return", "pct", "How loud the echo is in the mix."),
      c("Echo>plate", "Into reverb", "pct", "How much of the echo also goes to the reverb.")] },
    { t: "Reverb (plate)", h: "The big, smooth room around everything.", c: [
      c("Reverb", "Amount", "raw", "How much reverb is mixed in."),
      c("Size", "Size", "raw", "How big the room is. Also sets the echo and reverb tails when on Auto."),
      c("Plate dec", "Tail length", "plate", "How long the reverb takes to die.", { auto: true }),
      c("Plate damp", "Darkness", "pct", "More takes the high end out of the tail."),
      c("Plate bw", "Brightness in", "pct", "How much of the high end goes into the reverb."),
      c("Plate mod", "Shimmer", "pct", "Slow wobble in the tail."),
      c("Plate ret", "Return", "pct", "How loud the reverb is in the mix.")] },
    { t: "Tape echo", h: "A warm, wobbling echo.", c: [
      c("Tape tone", "Tone", "pct", "Brightness of the tape echo."),
      c("Tape low", "Low cut", "pct", "Removes boom from the echo."),
      c("Wow", "Wow", "wow", "Slow wobble in the pitch, like old tape.")] },
    { t: "Echoplex", h: "A second, short echo.", c: [
      c("Plex fb", "Repeats", "pct", ""),
      c("Plex tone", "Tone", "pct", ""),
      c("Plex ret", "Return", "pct", "")] },
    { t: "Output", h: "", c: [c("Drive", "Soft drive", "x100", "Gentle saturation on the way out. More is warmer and denser.")] },
  ] },
  { id: "glitch", name: "Glitch", icon: "glitch", blurb: "Effects that chop and mangle the sound.", cards: [
    { t: "Stutter", h: "Repeats the drum hits inside a step while you hold it. The panel's SEL + GLO does the same.", hold: "Stutter", c: [
      c("Stutter depth", "Depth", "pct", "How many of the drum tracks stutter."),
      c("Stutter rate", "Rate", "strate", "How finely a hit is split. Auto goes finer the longer you hold."),
      c("Stutter build", "Build-up", "steps", "How many steps the stutter takes to reach full depth."),
      c("Stutter step", "Velocity step", "pct", "How much louder or softer each repeat is.")] },
  ] },
  { id: "device", name: "Device", icon: "device", blurb: "How the FM-1 talks to your computer.", cards: [
    { t: "Tuning & MIDI", h: "", c: [
      c("Tune", "Master tune", "cents", "Fine-tunes everything."),
      c("MIDI out", "Send notes", "onoff", "Sends the generated notes out over MIDI.", { toggle: true }),
      c("Ctl chan", "Control channel", "chan", "The MIDI channel the editor and your DAW use to change settings."),
      c("CC out", "Echo changes", "onoff", "Sends panel changes out so the editor and DAW lanes follow.", { toggle: true })] },
    { t: "MIDI in", h: "What the FM-1 takes from your DAW or keyboard. Each part listens on the channel it sends on: pad 1, bells 2, bass 3, drums 10. A part takes its notes the moment it gets one, and goes back to its own playing a few seconds after the notes stop.", c: [
      c("Clock in", "Clock and transport", "onoff", "Follows MIDI clock: the tempo, start, stop and song position of your DAW.", { toggle: true }),
      c("Pad in", "Pad notes", "playin", "Play: the pad plays the notes you send, like a synth. Guide: the notes you hold are the chord, and the pad still plays them its own way. Off: ignored."),
      c("Bells in", "Bells notes", "playin", "Play: each note strikes a bell. Guide: the notes you hold are the notes the bells choose from. Off: ignored."),
      c("Bass in", "Bass notes", "playin", "Play: the bass plays your notes. Guide: your note is the bass's root and it plays on in its own way. Off: ignored."),
      c("Drums in", "Drum notes", "drumin", "Play: a note that is a drum track's Note plays that track, at the velocity you send. Off: ignored.")] },
    { t: "Sound out", h: "The FM-1 always sends its sound over USB-C as a USB audio input, for your computer to record or play.", c: [
      c("Audio out", "Output", "onoff", "USB only turns the speaker and headphones off while a computer is connected: the sound goes over USB, and the MASTER knob sets its level. Unplugged, the speaker plays again.", { toggle: true, names: ["Speaker + USB", "USB only"] }),
      c("USB audio", "USB channels", "onoff", "Stereo is the mix. Stems is 11 channels, each part on its own: pad, bells, bass and the six drum tracks, all dry (no reverb or echo, so add your own). The FM-1 drops off USB for a moment and comes back, so the editor reconnects by itself.", { toggle: true, names: ["Stereo", "Stems (11 ch)"] })] },
  ] },
];

// The per-loop table (Bells): rows of settings, one column per loop
export const LOOPS = [
  ["Loop{n} pan", "Place", "pan"], ["Loop{n} reg", "Pitch", "note"], ["Loop{n} idx", "Brightness", "x100"],
  ["Loop{n} dec", "Fade", "x100"], ["Loop{n} rat", "Colour shift", "shift"],
];

export const MUTES = [["Mute pad", "Pad", "pad"], ["Mute bells", "Bells", "bells"], ["Mute bass", "Bass", "bass"], ["Mute pulse", "Pulse", "pulse"]];
export const LEVELS = ["Pad", "Bells", "Bass", "Pulse"];

// Every name the layout places (cards' controls and the loop table's)
export function placed() {
  const s = [];
  for (const L of LAYERS) for (const k of L.cards) {
    for (const x of k.c) s.push(x.n);
    if (k.kit) s.push(...KIT_NAMES);
    if (k.loops) for (const [t] of LOOPS) for (let i = 1; i <= 4; i++) s.push(t.replace("{n}", i));
    if (k.hold) s.push(k.hold);
  }
  for (const [m] of MUTES) s.push(m);
  return s;
}
// The names in `table` the layout leaves out (they show under "Other")
export function others(table) { const p = new Set(placed()); return table.params.filter((q) => !p.has(q.name) && !q.retired).map((q) => q.name); }
