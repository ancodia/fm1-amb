// SPDX-License-Identifier: MPL-2.0
// KHARAYO remote protocol (docs/REMOTE.md), the editor's side: F0 7D 41 CMD ... F7. Values are three 7-bit bytes (value + 2^20).
export const HDR = [0xF0, 0x7D, 0x41];
const put2 = (v) => [(v >> 7) & 0x7F, v & 0x7F];
const get2 = (b, o) => (b[o] << 7) | b[o + 1];
const put3 = (v) => { const u = v + (1 << 20); return [(u >> 14) & 0x7F, (u >> 7) & 0x7F, u & 0x7F]; };
const get3 = (b, o) => ((b[o] << 14) | (b[o + 1] << 7) | b[o + 2]) - (1 << 20);
export const SET_MAX = 64;

export const hello = () => [...HDR, 0x01, 0xF7];
export const info = (i) => [...HDR, 0x02, ...put2(i), 0xF7];
export const trig = (track, vel = 100) => [...HDR, 0x05, track, vel, 0xF7];   // a drum track plays once
export const regen = () => [...HDR, 0x06, 0xF7];                              // new patterns for every drum track that is on
export const voices = (kind, start = 0) => [...HDR, 0x07, kind, ...put2(start), 0xF7];   // the library's names of a kind (0 pad, 1 bells, 2 bass, 3 drums)
export const voice = (kind, entry, track = 0) => [...HDR, 0x08, kind, ...put2(entry), track, 0xF7];   // an entry into the layer (the drum track)
export const pieceName = (piece, text) => text === undefined ? [...HDR, 0x09, piece, 0xF7]       // a piece's name: ask, or set (empty: its own again)
  : [...HDR, 0x09, piece, text.length, ...[...text].map((c) => c.charCodeAt(0)), 0xF7];
export const getRange = (first, n) => [...HDR, 0x03, ...put2(first), ...put2(n), 0xF7];   // at most GET_MAX
export const GET_MAX = 128;
export const getAll = () => [...HDR, 0x03, 0xF7];     // protocol 1 (older firmware): everything, no range
export function parseGetV1(f) { const b = f.slice(4, -1), n = get2(b, 0), v = []; for (let k = 0; k < n; k++) v.push(get3(b, 2 + 3 * k)); return v; }
export const set = (pairs) => {          // [[index, value], ...], at most SET_MAX
  if (pairs.length > SET_MAX) throw new Error("too many settings in one SET");
  return [...HDR, 0x04, ...put2(pairs.length), ...pairs.flatMap(([i, v]) => [...put2(i), ...put3(v)]), 0xF7];
};
export const setMany = (pairs) => { const o = []; for (let k = 0; k < pairs.length; k += SET_MAX) o.push(set(pairs.slice(k, k + SET_MAX))); return o; };

// An answer (whole frame, F0 and F7 included) -> {cmd, ...}; null when it isn't ours.
// the player's own sounds (firmware protocol 4): the list of a kind, save the layer's (or the drum track's) sound as new (id null) or over one,
// delete, rename. A name is up to 11 printable characters.
const text = (t) => [t.length, ...[...t].map((c) => c.charCodeAt(0))];
export const usounds = (kind) => [...HDR, 0x0A, kind, 0xF7];
export const usave = (kind, track, id, name) => [...HDR, 0x0C, kind, track, id == null ? 0x7F : id, ...text(name), 0xF7];
export const udel = (kind, id) => [...HDR, 0x0D, kind, id, 0xF7];
export const uname = (kind, id, name) => [...HDR, 0x0E, kind, id, ...text(name), 0xF7];
// step locks (firmware protocol 5): a key is track << 9 | step << 5 | field (amb.h LOCK_KEY); LOCKS gives the piece playing's, LOCKSET sets some
// (LOCK_NONE takes one away) and is answered with all of them. The device also sends LOCKS unasked when the panel changes them.
export const LOCK_NONE = -32768;
export const LF = { machine: 0, pitch: 1, follow: 2, decay: 3, sweep: 4, "sweep t": 5, colour: 6, shape: 7, tone: 8, velocity: 24, chance: 25 };
export const lockKey = (track, step, field) => (track << 9) | (step << 5) | field;     // track 0..5, step 0..15
export const LOCK_SET_MAX = 64;
export const locks = () => [...HDR, 0x0F, 0xF7];
export const lockSet = (pairs) => {       // [[key, value], ...], at most LOCK_SET_MAX
  if (pairs.length > LOCK_SET_MAX) throw new Error("too many locks in one LOCKSET");
  return [...HDR, 0x10, ...put2(pairs.length), ...pairs.flatMap(([k, v]) => [...put2(k), ...put3(v)]), 0xF7];
};
export function parse(f) {
  if (f.length < 5 || f[0] !== 0xF0 || f[1] !== 0x7D || f[2] !== 0x41 || f[f.length - 1] !== 0xF7) return null;
  const c = f[3], b = f.slice(4, -1);
  switch (c) {
    case 0x01: return { cmd: "hello", version: b[0], nparams: get2(b, 1), nrecipe: get2(b, 3), npieces: b[5], piece: b[6] ?? 0,
      hash: b.length >= 11 ? (b[7] << 21) | (b[8] << 14) | (b[9] << 7) | b[10] : null };   // the hash of the settings' table (none from older firmware)
    case 0x02: return { cmd: "info", i: get2(b, 0), global: !!(b[2] & 1), retired: !!(b[2] & 2), group: b[3], cc: b[4] === 127 ? -1 : b[4],
      lo: get3(b, 5), hi: get3(b, 8), def: get3(b, 11), name: String.fromCharCode(...b.slice(14)) };
    case 0x03: { const first = get2(b, 0), n = get2(b, 2), v = []; for (let k = 0; k < n; k++) v.push(get3(b, 4 + 3 * k)); return { cmd: "get", first, values: v }; }
    case 0x04: return { cmd: "set", taken: get2(b, 0) };
    case 0x05: return { cmd: "trig", track: b[0] };
    case 0x06: return { cmd: "regen" };
    case 0x07: { const names = []; let o = 6; for (let k = 0; k < b[5]; k++) { const n = b[o++]; names.push(String.fromCharCode(...b.slice(o, o + n))); o += n; }
      return { cmd: "voices", kind: b[0], total: get2(b, 1), start: get2(b, 3), names }; }
    case 0x08: return { cmd: "voice", kind: b[0], entry: get2(b, 1), track: b[3] };
    case 0x09: return { cmd: "name", piece: b[0], name: String.fromCharCode(...b.slice(2, 2 + b[1])) };
    case 0x0A: { const sounds = []; let o = 2; for (let k = 0; k < b[1]; k++) { const id = b[o], machine = b[o + 1], n = b[o + 2]; sounds.push({ id, machine, name: String.fromCharCode(...b.slice(o + 3, o + 3 + n)) }); o += 3 + n; }
      return { cmd: "usounds", kind: b[0], sounds }; }
    case 0x0C: case 0x0D: case 0x0E: return { cmd: c === 0x0C ? "usave" : c === 0x0D ? "udel" : "uname", kind: b[0], id: b[1] };
    case 0x0F: { const n = get2(b, 0), l = []; for (let k = 0; k < n; k++) l.push([get2(b, 2 + 5 * k), get3(b, 4 + 5 * k)]); return { cmd: "locks", locks: l }; }
    case 0x7F: return { cmd: "error", code: b[0] };
  }
  return null;
}

// The control-channel messages (the DAW's route): a setting's CC, its value spread over the range; NRPN exact.
export const cc = (ch, n, v) => [0xB0 | (ch - 1), n, v];
export const ccValue = (p, v) => p.hi === p.lo ? 0 : Math.round(((Math.min(Math.max(v, p.lo), p.hi) - p.lo) * 127) / (p.hi - p.lo));
export const nrpn = (ch, i, p, v) => { const d = Math.min(Math.max(v, p.lo), p.hi) - p.lo;
  return [cc(ch, 99, i >> 7), cc(ch, 98, i & 0x7F), cc(ch, 6, d >> 7), cc(ch, 38, d & 0x7F)]; };
