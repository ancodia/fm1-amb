// SPDX-License-Identifier: MPL-2.0
// The voice library and the pattern generator, as the firmware has them (app/voices.c, app/dsp/amb.c en_generate): the simulated
// device answers with these, and the tests hold them to the firmware's own output. The real device answers over SysEx.
import { MACHINES, MACHINE_INFO } from "./kit.js";

export const KINDS = ["Pad", "Bells", "Bass", "Drums"];

// ---- the library: what a voice is made of, by setting name ([first, last] of a run of settings). A drum voice's are the track's
// sound (machine .. tone, the two sends, the MIDI note); its level, place, choke and pattern stay.
const SPANS = [
  [["Pad tone", "Pad tone"], ["Bright", "Bright"], ["Swell", "Swell"], ["Pad rise", "Pad high"], ["Vowel from", "Vib rate"]],
  [["Bell tone", "Bell tone"], ["Bell oct", "Bell oct"], ["Bell idx", "Humanize"], ["Loop1 pan", "Loop4 rat"], ["Ratio 1", "Ratio 5"], ["Bell op3 rat", "Bell noise"]],
  [["Bass oct", "Fifth"], ["Bass sine", "Bass verb"], ["Bass wave", "Bass drive"]],
];
const DRUM_SPANS = [["machine", "tone"], ["reverb", "echo"], ["note", "note"]];
const DRUM_ORDER = ["machine", "pitch", "follow", "decay", "sweep", "sweep t", "colour", "shape", "tone", "level", "pan", "reverb", "echo", "chokes", "note"];
const STOCK_NOTE = [0, 36, 38, 42, 39, 39, 39];

// the settings (indexes) of a kind's voice, for a drum track (1..6)
function indexes(table, kind, track) {
  const at = (n) => table.params.findIndex((p) => p.name === n), out = [];
  if (kind === 3) {
    for (const [a, b] of DRUM_SPANS) for (let k = DRUM_ORDER.indexOf(a); k <= DRUM_ORDER.indexOf(b); k++) out.push(at(`T${track} ${DRUM_ORDER[k]}`));
    out.push(at(`T${track} filter`), at(`T${track} crush`));          // and the track's tone and crush
  } else {
    for (const [a, b] of SPANS[kind]) for (let i = at(a); i <= at(b); i++) out.push(i);
  }
  return out;
}

// an entry's values, [[index, value] ...], for the layer (the drum track)
function entryValues(table, kind, e, track) {
  const idx = indexes(table, kind, kind === 3 ? (e.piece < 0 ? 1 : e.track + 1) : 0);
  const dest = kind === 3 ? indexes(table, kind, track + 1) : idx;
  let src;
  if (e.piece < 0) {                                  // a machine's stock voice
    const v = MACHINE_INFO[e.track].voice, t = { machine: e.track, reverb: 15, echo: 5, note: STOCK_NOTE[e.track], ...v };
    src = idx.map((i) => t[table.params[i].name.replace(/^T\d /, "")] ?? 0);
  } else {
    src = idx.map((i) => table.pieces[e.piece].v[i]);
  }
  return dest.map((d, k) => [d, src[k]]);
}

// the library of a kind: the eight recipes' voices (the same sound once), and for the drums the stock machines first
export function library(table, kind) {
  const list = [], seen = new Set(), push = (e) => { const key = JSON.stringify(entryValues(table, kind, e, 0).map((x) => x[1])); if (!seen.has(key)) { seen.add(key); list.push(e); } };
  if (kind === 3) {
    for (let m = 1; m < MACHINES.length; m++) push({ piece: -1, track: m });
    table.pieces.forEach((pc, p) => { for (let t = 0; t < 6; t++) if (pc.v[table.params.findIndex((q) => q.name === `T${t + 1} machine`)]) push({ piece: p, track: t }); });
  } else {
    table.pieces.forEach((pc, p) => push({ piece: p, track: 0 }));
  }
  return list.map((e) => ({ ...e, name: voiceName(table, kind, e) }));
}
// the whole name, as the firmware's voice_label: "Kick", "Kick - Night Bus", "Metal 2 - Garden" (the track's number when the piece has more than one of the machine)
function voiceName(table, kind, e) {
  if (kind !== 3) return table.pieces[e.piece].name.slice(0, 23);
  if (e.piece < 0) return MACHINES[e.track];
  const mach = (t) => table.pieces[e.piece].v[table.params.findIndex((q) => q.name === `T${t + 1} machine`)], m = mach(e.track);
  const same = [0, 1, 2, 3, 4, 5].filter((t) => mach(t) === m).length;
  return (MACHINES[m] + (same > 1 ? ` ${e.track + 1}` : "") + " - " + table.pieces[e.piece].name).slice(0, 23);
}
// the settings a voice sets: [[index, value] ...]
export const voiceValues = (table, kind, entry, track) => { const e = library(table, kind)[entry]; return e ? entryValues(table, kind, e, track) : null; };

// ---- new patterns: a machine's steps, hits (at Hits 100) and turn ranges (amb.c GEN); the seed makes the same patterns
const GEN = [null, [16, 16, 5, 8, 0], [16, 16, 3, 5, 4], [8, 16, 6, 11, -1], [5, 13, 3, 6, -1], [5, 13, 3, 6, -1], [7, 16, 2, 4, -1]];
const next = (st) => { st.s = (Math.imul(st.s, 1664525) + 1013904223) >>> 0; return st.s >>> 8; };
const range = (st, lo, hi) => (hi > lo ? lo + (next(st) % (hi - lo + 1)) : lo);
// the new patterns for machines (an array of six, 0 Off) and a seed: [{steps, hits, turn} | null x 6]
export function generate(machines, seed) {
  return machines.map((m, t) => {
    if (m <= 0 || m >= GEN.length) return null;
    const g = GEN[m], st = { s: (Math.imul(seed >>> 0, 2654435761) ^ Math.imul(t + 1, 0x9E3779B9)) >>> 0 };
    next(st);
    const n = range(st, g[0], g[1]), hits = range(st, g[2], Math.min(g[3], n));
    return { steps: n, hits, turn: g[4] >= 0 ? g[4] % n : range(st, 0, n - 1) };
  });
}
// a track turned on with no hits plays: its machine's middle (amb.c en_track_on); the hits, or 0 if it already has some
export const trackOnHits = (machine, steps, ghits) => (machine > 0 && machine < GEN.length && !ghits ? Math.min(Math.floor((GEN[machine][2] + GEN[machine][3]) / 2), steps) : 0);
