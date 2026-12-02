// SPDX-License-Identifier: MPL-2.0
// A device the editor talks to: the FM-1 over Web MIDI, or a simulated one (no hardware: try the editor, test it).
import * as P from "./proto.js";
import { library, voiceValues, generate, trackOnHits } from "./library.js";
import { MACHINES as MACH } from "./kit.js";

// What the editor needs of a device: ask(frame) -> answer frame (a promise), send(bytes), onEcho(fn(i, value)), close().
export class Sim {            // answers like the firmware (app/remote_core.c) from the table (params.json)
  constructor(table) { this.t = table; this.v = table.params.map((p) => p.def); this.echo = () => {}; this.name = "Simulated KHARAYO"; }
  onEcho(fn) { this.echo = fn; }
  send() {}
  close() {}
  async ask(f) {
    const [h0, h1, h2, c] = f, b = f.slice(4, -1), t = this.t, n = t.params.length;
    const put2 = (v) => [(v >> 7) & 0x7F, v & 0x7F], put3 = (v) => { const u = v + (1 << 20); return [(u >> 14) & 0x7F, (u >> 7) & 0x7F, u & 0x7F]; };
    if (h0 !== 0xF0 || h1 !== 0x7D || h2 !== 0x41) return null;
    const out = (cmd, body) => [...P.HDR, cmd, ...body, 0xF7];
    if (c === 1) return out(1, [t.version, ...put2(n), ...put2(t.nrecipe), t.npieces, this.piece ?? 0, ...(t.hash == null ? [] : [(t.hash >> 21) & 0x7F, (t.hash >> 14) & 0x7F, (t.hash >> 7) & 0x7F, t.hash & 0x7F])]);
    if (c === 2) { if (b.length < 2) return out(0x7F, [2]); const i = (b[0] << 7) | b[1]; if (i >= n) return out(0x7F, [3]);
      const p = t.params[i]; return out(2, [...put2(i), (p.global ? 1 : 0) | (p.retired ? 2 : 0), p.group, p.cc, ...put3(p.lo), ...put3(p.hi), ...put3(p.def), ...[...p.name.slice(0, 15)].map((ch) => ch.charCodeAt(0) & 0x7F)]); }
    if (c === 3) { let first = 0, cnt = P.GET_MAX;
      if (b.length >= 4) { first = (b[0] << 7) | b[1]; cnt = (b[2] << 7) | b[3]; }
      first = Math.min(first, n); cnt = Math.min(cnt, P.GET_MAX, n - first);
      return out(3, [...put2(first), ...put2(cnt), ...this.v.slice(first, first + cnt).flatMap(put3)]); }
    if (c === 4) { const cnt = (b[0] << 7) | b[1]; if (cnt > P.SET_MAX || b.length < 2 + 5 * cnt) return out(0x7F, [2]); let k = 0;
      for (let j = 0; j < cnt; j++) { const o = 2 + 5 * j, i = (b[o] << 7) | b[o + 1], v = ((b[o + 2] << 14) | (b[o + 3] << 7) | b[o + 4]) - (1 << 20);
        if (i < n) { this.setOne(i, v); k++; } }
      return out(4, put2(k)); }
    if (c === 6) {                                      // new patterns, as the panel's SEL (app/ui.c regenerate)
      const at = (nm) => t.params.findIndex((q) => q.name === nm), seed = (this.v[at("Drum seed")] * 7919 + 13 + (this.seedStir ?? 0)) % 10000;
      const g = generate([1, 2, 3, 4, 5, 6].map((k) => this.v[at(`T${k} machine`)]), seed);
      this.v[at("Drum seed")] = seed; this.v[at("Drum mode")] = 0; if (!this.v[at("Hits")]) this.v[at("Hits")] = t.params[at("Hits")].def;
      g.forEach((r, k) => { if (r) { this.v[at(`T${k + 1} steps`)] = r.steps; this.v[at(`T${k + 1} gen hits`)] = r.hits; this.v[at(`T${k + 1} gen turn`)] = r.turn; } });
      return out(6, []); }
    if (c === 7 || c === 8) {
      if (b.length < (c === 7 ? 3 : 4) || b[0] > 3) return out(0x7F, [b[0] > 3 && b.length ? 3 : 2]);
      const us = (this.us ||= [[], [], [], []])[b[0]], lib = library(t, b[0]), entry = (b[1] << 7) | b[2], total = us.length + lib.length;
      if (c === 7) { const names = [...us.map((u) => (b[0] === 3 ? MACH[u.machine] + " - " : "") + u.name), ...lib.map((e) => e.name)].slice(entry, entry + 24);
        return out(7, [b[0], ...put2(total), ...put2(entry), names.length, ...names.flatMap((nm) => [nm.length, ...[...nm].map((ch) => ch.charCodeAt(0) & 0x7F)])]); }
      if (entry >= total || b[3] >= 6) return out(0x7F, [3]);
      if (entry < us.length) { for (const [i, v] of this.userValues(b[0], us[entry], b[3])) this.setOne(i, v); return out(8, [b[0], ...put2(entry), b[3]]); }
      const vv = voiceValues(t, b[0], entry - us.length, b[3]);
      if (!vv) return out(0x7F, [3]);
      for (const [i, v] of vv) this.setOne(i, v);
      return out(8, [b[0], ...put2(entry), b[3]]); }
    if (c >= 0x0A && c <= 0x0E && c !== 0x0B) return this.userSounds(c, b, out);
    if (c === 0x0F || c === 0x10) {                      // step locks of the piece playing, by key (app/remote_core.c)
      const lk = (this.locks ||= new Map()), ok = (key, v) => { const f = key & 31;
        if ((key >> 9) >= 6 || !(f <= 8 || f === P.LF.velocity || f === P.LF.chance)) return false; if (v === P.LOCK_NONE) return true;
        if (f === P.LF.velocity) return v >= 1 && v <= 100; if (f === P.LF.chance) return v >= 0 && v <= 100;
        const q = t.params.find((x) => x.name === `T1 ${["machine", "pitch", "follow", "decay", "sweep", "sweep t", "colour", "shape", "tone"][f]}`); return !!q && v >= q.lo && v <= q.hi; };
      if (c === 0x10) { const cnt = (b[0] << 7) | b[1]; if (cnt > P.LOCK_SET_MAX || b.length < 2 + 5 * cnt) return out(0x7F, [2]);
        for (let j = 0; j < cnt; j++) { const o = 2 + 5 * j, key = (b[o] << 7) | b[o + 1], v = ((b[o + 2] << 14) | (b[o + 3] << 7) | b[o + 4]) - (1 << 20);
          if (!ok(key, v)) continue; if (v === P.LOCK_NONE) lk.delete(key); else if (lk.size < 96 || lk.has(key)) lk.set(key, v); } }
      const ent = [...lk].sort((x, y) => x[0] - y[0]);
      return out(0x0F, [...put2(ent.length), ...ent.flatMap(([k, v]) => [...put2(k), ...put3(v)])]); }
    if (c === 9) { if (b.length < 1) return out(0x7F, [2]); if (b[0] >= t.npieces) return out(0x7F, [3]);
      this.names = this.names || Array(t.npieces).fill("");
      if (b.length > 1) { const len = b[1]; if (len > 11 || b.length !== 2 + len || b.slice(2).some((x) => x < 32 || x > 126)) return out(0x7F, [b.length !== 2 + len || len > 11 ? 2 : 3]);
        this.names[b[0]] = String.fromCharCode(...b.slice(2)); }
      const nm = this.names[b[0]] || ["Garden", "Departures", "Voices", "Piece 4", "Piece 5", "Piece 6", "Piece 7", "Piece 8"][b[0]];
      return out(9, [b[0], nm.length, ...[...nm].map((ch) => ch.charCodeAt(0))]); }
    if (c === 5) { if (b.length < 2) return out(0x7F, [2]); if (b[0] >= 6) return out(0x7F, [3]); this.trigs = (this.trigs || []).concat([[b[0], b[1]]]); return out(5, [b[0]]); }
    return out(0x7F, [1]);
  }
  // the player's own sounds, as app/usound.c keeps them: a sound is the layer's (the drum track's) settings by name, a track's with "T#" for its number
  names(kind, track) { const idx = voiceValues(this.t, kind, 0, track) || []; return idx.map(([i]) => this.t.params[i].name); }
  userValues(kind, u, track) { return u.vals.map(([n, v]) => [this.t.params.findIndex((p) => p.name === n.replace("T#", `T${track + 1}`)), v]); }
  userSounds(c, b, out) {
    const us = (this.us ||= [[], [], [], []]), put3 = (v) => { const x = v + (1 << 20); return [(x >> 14) & 0x7F, (x >> 7) & 0x7F, x & 0x7F]; };
    const kind = b[0], list = us[kind], name = (a, n) => String.fromCharCode(...b.slice(a, a + n));
    if (kind > 3) return out(0x7F, [3]);
    const okName = (a, n) => n <= 11 && b.length === a + n && b.slice(a).every((x) => x >= 32 && x <= 126);
    if (c === 0x0A) return out(0x0A, [kind, list.length, ...list.flatMap((u) => [u.id, u.machine, u.name.length, ...[...u.name].map((ch) => ch.charCodeAt(0))])]);
    if (c === 0x0C) {
      if (b.length < 4 || b[1] >= 6 || !okName(4, b[3])) return out(0x7F, [b.length < 4 || b[3] > 11 ? 2 : 3]);
      let id = b[2], at = list.findIndex((u) => u.id === id);
      if (id === 0x7F) { if (list.length >= 32) return out(0x7F, [4]); for (id = 0; list.some((u) => u.id === id); id++); at = -1; }
      else if (at < 0) return out(0x7F, [3]);
      const track = b[1], at_ = (n) => this.t.params.findIndex((p) => p.name === n);
      const u = { id, name: name(4, b[3]), machine: kind === 3 ? this.v[at_(`T${track + 1} machine`)] : 0,
        vals: this.names(kind, kind === 3 ? track : 0).map((n) => [kind === 3 ? n.replace(`T${track + 1} `, "T# ") : n, this.v[at_(n)]]) };
      if (at >= 0) list[at] = u; else { list.push(u); list.sort((x, y) => x.id - y.id); }
      return out(0x0C, [kind, id]);
    }
    if (c === 0x0D) { const at = list.findIndex((u) => u.id === b[1]); if (b.length < 2 || at < 0) return out(0x7F, [b.length < 2 ? 2 : 3]); list.splice(at, 1); return out(0x0D, [kind, b[1]]); }
    if (b.length < 3 || !okName(3, b[2])) return out(0x7F, [b.length < 3 || b[2] > 11 ? 2 : 3]);
    const u = list.find((x) => x.id === b[1]); if (!u) return out(0x7F, [3]);
    u.name = name(3, b[2]); return out(0x0E, [kind, b[1]]);
  }
  setOne(i, v) {                                         // a setting as the knob sets it; a track turned on with no hits gets its machine's
    const t = this.t, p = t.params[i]; this.v[i] = Math.min(Math.max(v, p.lo), p.hi);
    const m = /^T(\d) machine$/.exec(p.name);
    if (m) { const at = (nm) => t.params.findIndex((q) => q.name === nm), h = trackOnHits(this.v[i], this.v[at(`T${m[1]} steps`)], this.v[at(`T${m[1]} gen hits`)]); if (h) this.v[at(`T${m[1]} gen hits`)] = h; }
  }
  panel(i, v) { this.v[i] = v; this.echo(i, v); }      // a change made on the device's own screen
  panelLock(key, v) { const lk = (this.locks ||= new Map()); if (v === P.LOCK_NONE) lk.delete(key); else lk.set(key, v); if (this.onLocks) this.ask(P.locks()).then((f) => this.onLocks(f)); }   // a lock set on the panel: the editor is told
}

export class Midi {           // the FM-1 over Web MIDI (Chrome/Edge: SysEx needs the user's permission)
  constructor(inp, out) { this.inp = inp; this.out = out; this.name = inp.name; this.wait = []; this.echo = () => {}; this.nrpn = {};
    inp.onmidimessage = (e) => this.on([...e.data]); }
  onEcho(fn) { this.echo = fn; }
  send(bytes) { this.out.send(bytes); }
  close() { this.inp.onmidimessage = null; }
  ask(f, ms = 1000) { return new Promise((res, rej) => { const w = { res, lock: f[3] === 0x0F || f[3] === 0x10, t: setTimeout(() => { this.wait = this.wait.filter((x) => x !== w); rej(new Error("no answer")); }, ms) };
    this.wait.push(w); this.send(f); }); }
  on(m) {
    if ((m[0] & 0xF0) === 0xC0 && (m[0] & 0xF) + 1 === this.ctlch) { if (this.onPiece) this.onPiece(m[1]); return; }   // the panel chose a piece
    if (m[0] === 0xF0) {
      if (m[3] === 0x0F) {                              // the step locks: answers LOCKS and LOCKSET, and comes unasked when the panel changes them
        const k = this.wait.findIndex((x) => x.lock); if (k >= 0) { const [w] = this.wait.splice(k, 1); clearTimeout(w.t); w.res(m); }
        if (this.onLocks) this.onLocks(m); return; }
      const k = this.wait.findIndex((x) => !x.lock), w = k >= 0 ? this.wait.splice(k, 1)[0] : null; if (w) { clearTimeout(w.t); w.res(m); } return; }
    const r = panelCC(this, m); if (r) this.echo(r[0], r[1]);
  }
}
// what the panel changed, as a CC (or an NRPN, where a setting has no CC): [index, value], or null. st: { table, ctlch, nrpn } (its NRPN state is kept in it)
export function panelCC(st, m) {
  if ((m[0] & 0xF0) !== 0xB0 || !st.table) return null;
  const [, n, v] = m, ch = (m[0] & 0xF) + 1; if (ch !== st.ctlch) return null;
  const p = st.table.params.find((q) => q.cc === n && q.cc !== 127);
  if (p) return [p.i, p.lo + Math.round((v * (p.hi - p.lo)) / 127)];
  const s = (st.nrpn ||= {}); if (n === 99) s.msb = v; else if (n === 98) s.lsb = v; else if (n === 6) { s.d = v << 7; s.f = 1; } else if (n === 38 && s.f) {
    const i = ((s.msb || 0) << 7) | (s.lsb || 0), q = st.table.params[i]; if (q) return [i, q.lo + (s.d | v)]; }
  return null;
}

// Inside the CLAP plug-in (plugin/): the window's host gives window.khSend(bytes) (to the FM-1's second port) and calls window.khRecv(bytes)
// with what comes back, window.khSet([[i, v], ...]) when the DAW's automation moves a setting.
export class Native extends Midi {
  constructor() { super({}, { send: (b) => window.khSend([...b]) }); this.name = "KHARAYO FM-1 (plug-in)"; window.khRecv = (m) => this.on(m);
    window.khSet = (l) => { for (const [i, v] of l) this.echo(i, v); }; }
}

// Inside the Android app (android/): the app owns the USB MIDI ports (android.media.midi), finds the one that answers HELLO, and gives
// window.KhNative.send(json bytes) and open(); what comes back is window.khRecv(bytes), one whole message at a time.
export class App extends Midi {
  constructor(name) { super({}, { send: (b) => window.KhNative.send(JSON.stringify([...b])) }); this.name = name; window.khRecv = (m) => this.on(m); }
  close() { window.khRecv = () => {}; }
}

export async function connect() {
  if (window.KhNative) {
    const r = await new Promise((res) => { window.khOpened = res; window.KhNative.open(); });
    if (!r.ok) throw new Error(r.error);
    return new App(r.name);
  }
  if (!navigator.requestMIDIAccess) throw new Error("This browser has no Web MIDI. Use Chrome or Edge (on Android, Chrome; an iPhone's browsers have none).");
  let acc;
  try { acc = await navigator.requestMIDIAccess({ sysex: true }); }
  catch (e) { throw new Error("MIDI was not allowed. Allow \"MIDI devices\" for this site in the browser's site settings, then try again."); }
  // The FM-1 has two USB MIDI ports: the first is a DAW's (notes, clock), the second ("MIDI 2") is for this editor, so a DAW can hold
  // the first at the same time. Older firmware has one. A phone may name the ports differently (or not at all), so the likely ports are
  // asked in turn: the one that answers HELLO is the editor's.
  const like = (l) => { const m = l.filter((p) => /fm-?1|kharayo/i.test(p.name)); return m.length ? m : l; };
  const rank = (p) => (/midi 2|editor/i.test(p.name) ? 0 : 1);
  const ins = like([...acc.inputs.values()]), outs = like([...acc.outputs.values()]).sort((a, b) => rank(a) - rank(b));
  if (!ins.length || !outs.length) throw new Error("No FM-1 found. Plug it in over USB with a data cable (on a phone, USB-C with OTG, allowed for this app), then try again.");
  for (const out of outs) {
    const inp = await new Promise((res) => {
      const t = setTimeout(() => { for (const i of ins) i.onmidimessage = null; res(null); }, 700);
      for (const i of ins) i.onmidimessage = (e) => { if (e.data[0] === 0xF0 && e.data[3] === 1) { clearTimeout(t); for (const k of ins) k.onmidimessage = null; res(i); } };
      try { out.send(P.hello()); } catch (_) { clearTimeout(t); res(null); }
    });
    if (inp) return new Midi(inp, out);
  }
  throw new Error("The FM-1 did not answer on any MIDI port. Is it the KHARAYO firmware? Unplug it, plug it in again and retry.");
}

// The settings' table. HELLO carries a hash of the firmware's table: when it is the one in params.json (bundled with the editor, and
// with the plug-in), or one read before (kept in localStorage), the table is not asked for: 348 INFO round trips are most of the time
// the editor takes to open. A firmware with no hash (older) is read setting by setting, as before.
const asInfo = (p) => ({ cmd: "info", i: p.i, global: !!p.global, retired: !!p.retired, group: p.group, cc: p.cc === 127 ? -1 : p.cc, lo: p.lo, hi: p.hi, def: p.def, name: p.name });
const tableKey = (hash) => "kharayo.table." + hash;
function cachedTable(hash) { try { const s = typeof localStorage !== "undefined" && localStorage.getItem(tableKey(hash)); return s ? JSON.parse(s) : null; } catch (_) { return null; } }
function cacheTable(hash, params) {
  try { if (typeof localStorage === "undefined") return; for (let i = localStorage.length - 1; i >= 0; i--) { const k = localStorage.key(i); if (k && k.startsWith("kharayo.table.")) localStorage.removeItem(k); }
        localStorage.setItem(tableKey(hash), JSON.stringify(params)); } catch (_) {}
}
export async function readTable(dev, progress = () => {}, bundled = null) {
  const h = P.parse(await dev.ask(P.hello()));
  if (!h || h.cmd !== "hello") throw new Error("That is not a KHARAYO.");
  const head = { version: h.version, nrecipe: h.nrecipe, npieces: h.npieces, piece: h.piece };
  if (h.hash != null) {
    if (bundled && bundled.hash === h.hash && bundled.params?.length === h.nparams) return { ...head, params: bundled.params.map(asInfo), from: "bundled" };
    const c = cachedTable(h.hash); if (c && c.length === h.nparams) return { ...head, params: c, from: "cache" };
  }
  const params = [];
  for (let i = 0; i < h.nparams; i++) { const r = P.parse(await dev.ask(P.info(i))); if (!r || r.cmd !== "info") throw new Error("Setting " + i + ": no answer"); params.push({ ...r }); progress(i + 1, h.nparams); }
  if (h.hash != null) cacheTable(h.hash, params);
  return { ...head, params, from: "device" };
}
export async function readValues(dev, count, version = 2) {         // the settings in chunks (one GET answers at most GET_MAX)
  if (version < 2) { const f = await dev.ask(P.getAll()); if (!f || f[3] !== 3) throw new Error("No values"); return P.parseGetV1(f); }   // older firmware
  const out = [];
  while (out.length < count) {
    const r = P.parse(await dev.ask(P.getRange(out.length, Math.min(P.GET_MAX, count - out.length))));
    if (!r || r.cmd !== "get" || r.first !== out.length || !r.values.length) throw new Error("No values");
    out.push(...r.values);
  }
  return out;
}
