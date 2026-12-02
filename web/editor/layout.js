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
  barsz: (v) => v + (v === 1 ? " bar" : " bars"),
  mask3: (v) => { const n = [0, 1, 2].filter((k) => v >> k & 1).length; return n === 3 ? "All" : n === 0 ? "None" : ["Pad", "Lead", "Bass"].filter((_, k) => v >> k & 1).join(", "); },
  mask6: (v) => { const n = [0, 1, 2, 3, 4, 5].filter((k) => v >> k & 1).length; return n === 6 ? "All" : n === 0 ? "None" : n + " of 6"; },
  tone: (v) => (v ? "Formant" : "FM keys"),
  chan: (v) => "Ch " + v,
  semi60: (v) => (v - 60 > 0 ? "+" : "") + (v - 60) + " semitones",
  ratio4: (v) => "×" + n1(0.5 + v * 0.04, 2),
  bursts: (v) => (v > 66 ? "3 bursts" : v > 33 ? "2 bursts" : "1 burst"),
  chokes: (v) => (v ? "Track " + v : "Nothing"),
  playin: (v) => ["Off", "Play", "Follow"][v] ?? v,
  drumin: (v) => (v ? "Play" : "Off"),
  tonefx: (v) => (v < 0 ? "Low-pass " + -v : v > 0 ? "High-pass " + v : "Off"),
  vowel: (v) => ["oo", "oh", "ah", "eh", "ee", "ih"][v] ?? v,
  wave: (v) => ["Sine", "Triangle", "Saw", "Square"][v] ?? v,
  hz10: (v) => (v < 0 ? "Auto" : n1(v / 10, 1) + " Hz"),
  strate: (v) => ["Auto", "1/2", "1/3", "1/4"][v] ?? v,
  backdrop: (v) => ["Moving", "Still", "Off"][v] ?? v,
  bmode: (v) => ["Drone", "Arp", "Pattern", "Pulse"][v] ?? v,
  brate: (v) => ["1/4", "1/8", "1/8T", "1/16"][v] ?? v,
  bshape: (v) => ["Up", "Down", "Up-down", "Random"][v] ?? v,
  dlen: (v) => ["1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars"][v] ?? v,
  alen: (v) => ["1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars"][v] ?? v,
  warp: (v) => (v === 50 ? "None" : v < 50 ? "−" + (50 - v) : "+" + (v - 50)),
  wshape: (v) => { const i = Math.min(Math.floor(v / 100), 3), r = v - 100 * i, N = ["Sine", "Triangle", "Saw", "Square"]; return r ? `${N[i]} → ${N[i + 1]} ${r}%` : N[i]; },
  detune: (v) => "±" + n1(v / 2, 1) + " cents",
  lkfollow: (v) => (v ? "Hits" : "Steps"),
  steps: (v) => (v === 0 ? "At once" : v + (v === 1 ? " step" : " steps")),
};
// The settings whose choice is a short list, drawn as a select (not a slider): [fmt, values]
export const CHOICE = { vowel: ["oo", "oh", "ah", "eh", "ee", "ih"], wave: ["Sine", "Triangle", "Saw", "Square"], strate: ["Auto", "1/2", "1/3", "1/4"], playin: ["Off", "Play", "Follow"], backdrop: ["Moving", "Still", "Off"], bmode: ["Drone", "Arp", "Pattern", "Pulse"], brate: ["1/4", "1/8", "1/8T", "1/16"], bshape: ["Up", "Down", "Up-down", "Random"], dlen: ["1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars"], alen: ["1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars"], lkfollow: ["Steps", "Hits"], drumin: ["Off", "Play"], mode: MODES, root: NOTES, etime: ETIMES, chokes: ["None", "Track 1", "Track 2", "Track 3", "Track 4", "Track 5", "Track 6"] };
// "Auto" (follow Size) is the setting's lowest value
export const AUTO = new Set(["Echo fb", "Plate dec"]);

// The drum kit's settings: "T1 machine" .. "T6 gen turn" (kit.js draws them, as a step grid and a sound card)
export const KIT_FIELDS = ["machine", "pitch", "follow", "decay", "sweep", "sweep t", "colour", "shape", "tone", "level", "pan", "reverb", "echo",
  "chokes", "note", "hits lo", "hits hi", "acc lo", "acc hi", "steps", "gen hits", "gen turn"];
export const KIT_FX = ["filter", "crush"];            // after the others: the track's own tone and crush
export const KIT_NAMES = ["Drum mode", "Drum seed", ...[1, 2, 3, 4, 5, 6].map((t) => `T${t} mute`), ...[1, 2, 3, 4, 5, 6].flatMap((t) => [...KIT_FIELDS, ...KIT_FX].map((f) => `T${t} ${f}`))];

// c(name, label, fmt, help)
const c = (n, l, f, h, o) => ({ n, l, f, h, o });
export const LAYERS = [
  { id: "song", name: "Song", icon: "song", blurb: "Key, tempo and how the patch unfolds.", cards: [
    { t: "Play", depth: "play", h: "What you turn while it runs.", c: [
      c("Tempo", "Tempo", "bpm", "The speed of the drums and the delay timing."),
      c("Density", "Density", "pct", "How many notes the generative parts play."),
      c("Evolve", "Evolve", "pct", "How often chords and patterns change."),
      c("Drift", "Drift", "drift", "How slowly the patch drifts. Longer is calmer.")] },
    { t: "Harmony", depth: "shape", h: "", c: [
      c("Root", "Key", "root", "The home note of the scale."),
      c("Mode", "Scale", "mode", "The notes the chords and the lead choose from."),
      c("Motion", "Motion", "pct", "How much the sounds move in the stereo field.")] },
    { t: "Chord weights", depth: "shape", h: "How likely the chord is to move to each degree of the scale.", c:
      ["I", "II", "III", "IV", "V", "VI", "VII"].map((r) => c("Move " + r, r, "x10", "")) , bars: true },
    { t: "Arrange", depth: "shape", h: "Now and then a part drops out for a while and comes back, the way a player would. Never more than half of the chosen parts at once.", c: [
      c("Dropout", "Chance", "pct", "The chance, each bar, that one of the chosen parts drops out. 0 is off."),
      c("Dropout length", "Length", "dlen", "How long it is gone.", { choice: true }),
      c("Dropout random", "Random", "pct", "0 starts on the bar line and lasts the length. More varies the length and starts on a later beat."),
      c("Dropout layers", "Layers", "mask3", "Which of the pad, lead and bass can drop out.", { mask: 3 }),
      c("Dropout drums", "Drum tracks", "mask6", "Which of the six drum tracks can drop out.", { mask: true })] },
    { t: "Entry", depth: "deep", h: "How a new patch comes in. None of these are saved with a patch.", c: [
      c("Fade in", "Fade in", "bars", "A new patch comes in over this many bars, the drums one track at a time. 0 is at once."),
      c("Drum wait", "Delay", "barsz", "Bars of the new patch before the first drum track comes in. Auto follows Fade in.", { auto: "Auto" }),
      c("Drum stagger", "Stagger", "barsz", "Bars between one drum track coming in and the next. 0 brings them in together. Auto follows Fade in.", { auto: "Auto" }),
      c("Period", "Period", "sec", "How long the long swell of the patch takes to turn, in seconds.")] },
  ] },
  { id: "pad", name: "Pad", icon: "pad", blurb: "The slow chords.", cards: [
    { t: "Play", depth: "play", h: "What you turn while it runs.", c: [
      c("Pad", "Level", "raw", ""),
      c("Bright", "Brightness", "raw", "Opens the filter."),
      c("Swell", "Swell", "raw", "How long each chord takes to swell up."),
      c("Pad tone", "Type", "tone", "Formant is a vocal pad. FM keys is an electric-piano sound.", { toggle: true })] },
    { t: "Sound", depth: "shape", h: "", voice: 0, c: [
      c("Pad cut", "Cutoff", "hz", "Lower is darker.")] },
    { t: "Envelope", depth: "shape", h: "Each chord breathes in and out.", env: true, c: [
      c("Pad breath", "Length", "s10", "How long one breath lasts."),
      c("Pad rise", "Attack", "pct", "How far through the breath it is fully up."),
      c("Pad hang", "Hold", "pct", "Where it starts to fall."),
      c("Pad fall", "Release", "pct", "Where it has fully faded.")] },
    { t: "Width & Range", depth: "shape", h: "", c: [
      c("Pad spread", "Width", "pct", "How far the four voices spread left and right."),
      c("Pad low", "Low note", "note", ""),
      c("Pad high", "High note", "note", "")] },
    { t: "FM keys", depth: "deep", h: "Used when the type is FM keys.", only: "rhodes", c: [
      c("FM keys idx", "FM index", "x100", "The bark of the keys at rest."),
      c("FM keys br", "Index ← Bright", "x100", "How much Brightness adds bark."),
      c("FM keys sw", "Index ← Swell", "x100", "How much bark comes with each breath."),
      c("FM keys 2nd", "2nd harmonic", "pct", "A higher tone that adds sparkle.")] },
    { t: "Formant", depth: "deep", h: "Used when the type is Formant.", only: "voices", c: [
      c("Wave tri", "Triangle", "pct", ""),
      c("Wave saw", "Saw", "pct", ""),
      c("Wave sine", "Sine", "pct", ""),
      c("Formant Q1", "Formant 1 Q", "x100", "How sharply the first vowel is picked out."),
      c("Formant Q2", "Formant 2 Q", "x100", "How sharply the second vowel is picked out."),
      c("Formant 2", "Formant 2 mix", "pct", "How much of the second vowel is mixed in."),
      c("Pad body", "Body", "pct", "Low weight in the voices.")] },
    { t: "Vowels", depth: "deep", h: "Used when the type is Formant. The type knob sweeps from one vowel to the other, through the ones between.", only: "voices", c: [
      c("Vowel from", "Vowel from", "vowel", "The vowel at the dark end of the colour sweep.", { choice: true }),
      c("Vowel to", "Vowel to", "vowel", "The vowel at the bright end.", { choice: true }),
      c("Vibrato", "Vibrato", "raw", "How far the pitch wavers, in cents. 0 is steady."),
      c("Vib rate", "Vib rate", "hz10", "How fast it wavers. Auto gives each voice its own rate.", { auto: "Auto" })] },
  ] },
  { id: "lead", name: "Lead", icon: "bells", blurb: "Notes that ring and fade.", cards: [
    { t: "Play", depth: "play", h: "What you turn while it runs.", c: [
      c("Lead", "Level", "raw", ""),
      c("Lead tone", "Damping", "raw", "Low is glassy and bright. High is soft and round."),
      c("Lead ring", "Decay", "s10", "How long a middle note rings."),
      c("Lead skip", "Skip", "pct", "The chance a lead lane skips a note.")] },
    { t: "Sound", depth: "shape", h: "", voice: 1, c: [
      c("Lead oct", "Octave", "oct", ""),
      c("Lead idx", "FM index", "x100", "Brightness once the note has settled."),
      c("Lead fade", "Index decay", "ms", "The shortest time the extra brightness takes to fade.")] },
    { t: "Strike", depth: "shape", h: "How the note is struck.", c: [
      c("Lead idx+", "Strk idx", "x10", "Extra brightness in the first moment."),
      c("Lead fade+", "Index decay +", "ms", "More fade time, added for soft notes."),
      c("Strike", "Attack", "strike", "The speed of the hit on a sharp note."),
      c("Strike+", "Attack +", "strike", "Extra attack time on soft notes.")] },
    { t: "Jitter", depth: "shape", h: "", c: [
      c("Lead tilt", "Decay tilt", "tilt", "Higher notes ring shorter with more tilt."),
      c("Lead 8ve", "Octave chance", "pct", "The chance a note is joined by one an octave up."),
      c("Jitter", "Jitter", "human", "How late a note may land.")] },
    { t: "Lanes", depth: "deep", h: "Four lanes of different lengths, each with its own place and tone.", loops: true, c: [] },
    { t: "Op 3", depth: "deep", h: "A third operator bends the lead's modulator, and a burst of noise can sit on the strike.", c: [
      c("Lead op3 rat", "Op 3 ratio", "ratio4", "How fast the third operator runs against the modulator."),
      c("Lead op3 lvl", "Op 3 level", "pct", "How far it bends the note. 0 is off."),
      c("Lead noise", "Strike noise", "pct", "A few milliseconds of noise on the strike. 0 is off.")] },
    { t: "Ratios", depth: "deep", h: "The five ratios the lead chooses between. 1.00 is plain; others are metallic or hollow.", c:
      [1, 2, 3, 4, 5].map((i) => c("Ratio " + i, "Ratio " + i, "ratio", "")) },
  ] },
  { id: "bass", name: "Bass", icon: "bass", blurb: "The low note under each chord.", cards: [
    { t: "Play", depth: "play", h: "What you turn while it runs.", c: [
      c("Bass", "Level", "raw", ""),
      c("Bass cut", "Cutoff", "pct", "100 is open. Lower is darker."),
      c("Bass walk", "Walk", "pct", "The chance a note strays: dropped, an octave off, or a neighbour in the scale."),
      c("Bass skip", "Skip", "pct", "The chance the bass skips a chord.")] },
    { t: "Sequence", depth: "shape", h: "The bass holds the root under each chord (Drone), or steps at a rate: through the chord's tones (Arp), through a line made from the seed (Pattern), or on the root alone (Pulse).", c: [
      c("Bass mode", "Mode", "bmode", "Drone holds the root. Arp steps through the chord's tones. Pattern plays a line made from the seed (new patterns make a new line). Pulse strikes the root on a rhythm.", { choice: true }),
      c("Bass rate", "Rate", "brate", "How often it steps. 1/8T is the eighth-note triplet.", { choice: true }),
      c("Bass gate", "Gate", "pct", "How long each note lasts. 100 runs them together, and Glide slides from one to the next."),
      c("Bass gate var", "Gate spread", "pct", "How much the length of each note varies.")] },
    { t: "Arp", depth: "shape", h: "The order and reach of the arp.", when: { n: "Bass mode", v: [1], why: "Used when the bass Mode is Arp" }, c: [
      c("Bass shape", "Order", "bshape", "The order the arp goes through the chord's tones.", { choice: true }),
      c("Bass range", "Range", "raw", "How many octaves the arp covers.")] },
    { t: "Rhythm", depth: "shape", h: "Which steps of the line play, and which notes.", when: { n: "Bass mode", v: [2, 3], why: "Used when the bass Mode is Pattern or Pulse" }, c: [
      c("Bass density", "Density", "pct", "How many of the steps play."),
      c("Bass steps", "Steps", "raw", "The line's length. 3, 5 or 7 steps play against the bar."),
      c("Bass rotate", "Rotate", "raw", "Turns the rhythm along the line."),
      c("Bass accent", "Accent", "pct", "How much the first step of the line stands out from the others."),
      c("Bass leap", "Leap", "pct", "0 keeps to the root. 100 leaps about: the fifth, the octave, the third, a scale step, the low root.")] },
    { t: "Sound", depth: "shape", h: "", voice: 2, c: [
      c("Bass oct", "Octave", "oct", ""),
      c("Glide", "Glide", "raw", "How slowly it slides between notes."),
      c("Fifth", "Fifth %", "pct", "How often it plays the fifth instead of the root.")] },
    { t: "Filter", depth: "shape", h: "A low-pass that the note's own envelope can open.", c: [
      c("Bass res", "Resonance", "pct", "A peak at the cutoff."),
      c("Bass filt env", "Filter env", "pct", "How far the note's swell opens the filter."),
      c("Bass drive", "Drive", "pct", "Saturation after the filter.")] },
    { t: "Envelope", depth: "shape", h: "", c: [
      c("Bass atk", "Attack", "ms", ""),
      c("Bass rel", "Release", "ms", ""),
      c("Bass verb", "Reverb", "pct", "")] },
    { t: "Osc 1", depth: "deep", h: "The main tone, with an octave below and above it.", scope: "osc1", c: [
      c("Bass wave", "Wave", "wave", "The shape of the main tone: sine, triangle, saw or square.", { choice: true }),
      c("Bass sine", "Level", "pct", "How loud the main tone is, whatever its wave."),
      c("Osc1 warp", "Warp", "warp", "A square's pulse width. On the other waves it leans the shape one way or the other. 50 is none."),
      c("Bass sub", "Sub", "pct", "A sine an octave below."),
      c("Bass 2nd", "Harmonic", "pct", "A touch of sine an octave above, to be heard on small speakers.")] },
    { t: "Osc 2", depth: "deep", h: "A second tone, mixed in before the filter. Level 0 leaves it out.", scope: "osc2", c: [
      c("Osc2 level", "Level", "pct", "0 is off."),
      c("Osc2 shape", "Shape", "wshape", "Sine, triangle, saw and square, and every blend between them."),
      c("Osc2 oct", "Octave", "oct", "Above or below the note."),
      c("Osc2 warp", "Warp", "warp", "A square's pulse width. On the other waves it leans the shape one way or the other. 50 is none."),
      c("Osc detune", "Detune", "detune", "How far apart the two are tuned: one goes down, the other up, so they beat against each other.")] },
    { t: "Feel", depth: "deep", h: "Makes the sequenced bass less exact.", c: [
      c("Bass timing", "Jitter", "ms", "Each note lands up to this late, at random."),
      c("Bass vel var", "Velocity", "pct", "Each note's level varies by up to this much.")] },
  ] },
  { id: "drums", name: "Drums", icon: "pulse", blurb: "Six drum tracks.", cards: [
    { t: "Play", depth: "play", h: "What you turn while it runs.", c: [
      c("Drums", "Level", "raw", ""),
      c("Hits", "Hits", "raw", "How full the generated patterns are. 0 plays your fixed patterns."),
      c("Drum mutate", "Mutate", "pct", "How much the generated patterns change bar by bar. 0 holds still."),
      c("Drum skip", "Skip", "pct", "The chance, each bar and with Evolve, that the drums sit out a few bars. 15 is as it always was.")] },
    { t: "Groove", depth: "shape", h: "", c: [
      c("Swing", "Swing", "swing", "How late the off-beats land."),
      c("Hats", "Hat tone", "raw", "Hat brightness and length, on tracks set to follow it."),
      c("Hat choke", "Choke", "ms", "How fast a hit cuts the track it chokes.")] },
    { t: "Step locks", depth: "shape", h: "Hold a step on the panel (or right-click it here) to give it its own sound: machine, pitch, level, chance. These are for generated patterns.", c: [
      c("Lock follow", "Lock source", "lkfollow", "Steps: a lock stays on its step. Hits: it goes with its hit when the pattern turns.", { choice: true }),
      c("Variety", "Variety", "pct", "The generator gives each hit its own pitch, level, chance and decay. 0 plays them all alike.")] },
    { t: "Kit", depth: "shape", h: "Six tracks, each a drum voice. Draw patterns, or let the device make them.", kit: true, c: [] },
  ] },
  { id: "fx", name: "FX", icon: "space", blurb: "Delay, reverb, drive and the stutter.", cards: [
    { t: "Play", depth: "play", h: "What you turn while it runs.", c: [
      c("Echo", "Delay", "raw", "How much is sent to the delay."),
      c("Reverb", "Reverb", "raw", "How much is sent to the reverb."),
      c("Size", "Size", "raw", "Also sets the delay and reverb tails when on Auto."),
      c("Drive", "Drive", "x100", "Gentle saturation on the way out.")] },
    { t: "Delay", depth: "shape", h: "Tempo-timed repeats.", c: [
      c("Echo time", "Time", "etime", ""),
      c("Echo fb", "Feedback", "pct", "Auto follows Size.", { auto: true }),
      c("Echo ret", "Return", "pct", ""),
      c("Echo>plate", "To reverb", "pct", "How much of the delay also goes to the reverb.")] },
    { t: "Reverb", depth: "shape", h: "A plate reverb.", c: [
      c("Plate dec", "Decay", "plate", "", { auto: true }),
      c("Plate damp", "Damping", "pct", "More takes the high end out of the tail."),
      c("Plate bw", "Bandwidth", "pct", "How much high end goes into the reverb."),
      c("Plate mod", "Modulation", "pct", "Slow movement in the tail."),
      c("Plate ret", "Return", "pct", "")] },
    { t: "Stutter", depth: "shape", h: "Repeats the drum hits inside a step while held. SEL + GLO on the panel does the same.", hold: "Stutter", c: [
      c("Stutter depth", "Depth", "pct", "How many of the drum tracks stutter."),
      c("Stutter rate", "Rate", "strate", "How finely a hit is split. Auto goes finer the longer it is held."),
      c("Stutter build", "Build", "steps", "Steps to reach full depth."),
      c("Stutter step", "Vel step", "pct", "How much louder or softer each repeat is.")] },
    { t: "Stutter on", depth: "shape", h: "Which parts the stutter takes. The lead re-strikes its last note, the bass and the pad are chopped open and shut, the drum tracks repeat their hits.", cont: true, c: [
      c("Stutter pad", "Pad", "onoff", "", { toggle: true }),
      c("Stutter lead", "Lead", "onoff", "", { toggle: true }),
      c("Stutter bass", "Bass", "onoff", "", { toggle: true }),
      c("Stutter drums", "Drum tracks", "mask6", "Which of the six drum tracks stutter.", { mask: true })] },
    { t: "Tape", depth: "deep", h: "A warm, wobbling delay.", c: [
      c("Tape tone", "Tone", "pct", ""),
      c("Tape low", "Low cut", "pct", ""),
      c("Wow", "Wow", "wow", "Slow pitch wobble, like old tape.")] },
    { t: "Echo", depth: "deep", h: "A second, short delay.", c: [
      c("Plex fb", "Feedback", "pct", ""),
      c("Plex tone", "Tone", "pct", ""),
      c("Plex ret", "Return", "pct", "")] },
    { t: "Auto stutter", depth: "deep", h: "The stutter by itself: each period it may come, ending on the bar line like a fill into the downbeat.", c: [
      c("Auto stutter", "Auto stutter", "onoff", "", { toggle: true }),
      c("Auto every", "Every", "bars", "How often it is due, in bars."),
      c("Auto chance", "Chance", "pct", "100 comes every time it is due. Lower is now and then."),
      c("Auto length", "Length", "alen", "How long each one lasts, from a sixteenth to two bars.", { choice: true }),
      c("Auto random", "Random", "pct", "0 always ends on the bar line. More moves where it starts, and varies its length.")] },
  ] },
  { id: "setup", name: "Setup", icon: "device", blurb: "Tuning, MIDI and audio over USB.", cards: [
    { t: "Play", depth: "play", h: "What you turn while it runs. The panel also has Speaker and Lights here.", c: [
      c("Tune", "Tune", "cents", "Fine-tunes everything."),
      c("Ctl chan", "Ctl ch", "chan", "The MIDI channel the editor and your DAW use to change settings.")] },
    { t: "MIDI", depth: "shape", h: "", c: [
      c("MIDI out", "MIDI out", "onoff", "Sends the generated notes out over MIDI.", { toggle: true }),
      c("CC out", "CC out", "onoff", "Sends panel changes out so the editor and DAW lanes follow.", { toggle: true }),
      c("Clock in", "Clock in", "onoff", "Follows MIDI clock: tempo, start, stop and song position.", { toggle: true })] },
    { t: "MIDI in", depth: "shape", h: "Each part listens on the channel it sends on: pad 1, lead 2, bass 3, drums 10. The first note takes a part over; it goes back to its own playing a few seconds after the notes stop.", c: [
      c("Pad in", "Pad in", "playin", "Play: the pad plays your notes. Follow: held notes are the chord. Off: ignored."),
      c("Lead in", "Lead in", "playin", "Play: each note strikes the lead. Follow: held notes are the notes the lead chooses from. Off: ignored."),
      c("Bass in", "Bass in", "playin", "Play: the bass plays your notes. Follow: your note is its root. Off: ignored."),
      c("Drums in", "Drums in", "drumin", "Play: a note matching a track's Note plays that track at your velocity. Off: ignored.")] },
    { t: "Menus", depth: "shape", h: "On the FM-1, a layer's button steps Play, Shape, Deep. Off leaves out Deep: Play and Shape only. The editor always shows all three.", c: [
      c("Deep pages", "Deep pages", "onoff", "Whether the FM-1 has the Deep pages.", { toggle: true })] },
    { t: "Audio & start", depth: "deep", h: "The sound always goes over USB-C as a USB audio input.", c: [
      c("Autoplay", "Autoplay", "onoff", "Starts playing when the FM-1 is switched on. Off (the default) waits for PLAY.", { toggle: true }),
      c("Visual", "Visual", "backdrop", "The mandala behind the screen, here and on the FM-1. Moving drifts slowly; Still holds one picture (nothing redraws while idle); Off is a plain background.", { choice: true }),
      c("Audio out", "Output", "onoff", "USB only turns the speaker and headphones off while a computer is connected. Unplugged, the speaker plays again.", { toggle: true, names: ["Speaker + USB", "USB only"] }),
      c("USB audio", "USB audio", "onoff", "Stereo is the mix. Stems is 11 dry channels: pad, lead, bass and the six drum tracks. The FM-1 reconnects over USB when this changes.", { toggle: true, names: ["Stereo", "Stems (11 ch)"] })] },
  ] },
];

// The per-loop table (Bells): rows of settings, one column per loop
export const LOOPS = [
  ["Lane{n} pan", "Pan", "pan"], ["Lane{n} reg", "Pitch", "note"], ["Lane{n} idx", "FM index", "x100"],
  ["Lane{n} dec", "Decay", "x100"], ["Lane{n} rat", "Ratio shift", "shift"],
];

export const MUTES = [["Mute pad", "Pad", "pad"], ["Mute lead", "Lead", "bells"], ["Mute bass", "Bass", "bass"], ["Mute drums", "Drums", "pulse"]];
export const LEVELS = ["Pad", "Lead", "Bass", "Drums"];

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
