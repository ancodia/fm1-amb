// SPDX-License-Identifier: MPL-2.0
// The drum kit: six tracks, each one voice of a chosen machine with its own pattern. This file is the kit's data (the machines
// and what their settings mean, the starting kits, the Euclidean rings the device draws) and its page (the step grid and the
// sound card). The settings are the device's own, "T1 machine" .. "T6 gen turn" (layout.js KIT_FIELDS).

import { FMT } from "./layout.js";
import { LF, LOCK_NONE, lockKey } from "./proto.js";

export const NTRACKS = 6;
export const MACHINES = ["Off", "Kick", "Snare", "Metal", "FM", "Tone", "Noise"];
export const MACH_ICON = ["off", "kick", "snare", "metal", "fm", "tone", "noise"];
export const TRACK_NOTE = [36, 42, 46, 38, 39, 37];       // the MIDI note each track sends

// What each machine's settings mean. `c`: [field, label, formatter, help, options]; the rest (level, pan, sends, choke, note)
// is the same for all. `voice`: the sound a track gets when you pick the machine.
const V = (pitch, follow, decay, sweep, sweepT, colour, shape, tone) => ({ pitch, follow, decay, sweep, "sweep t": sweepT, colour, shape, tone });
export const MACHINE_INFO = [
  { blurb: "This track is silent.", c: [], voice: null },
  { blurb: "A low sine that falls into its note: the thump.", voice: V(36, 1, 450, 22, 12, 0, 0, -1), c: [
    ["pitch", "Note", "note", "The note it lands on."], ["follow", "Follow chord", "onoff", "Moves with the chord's root.", { toggle: true }],
    ["decay", "Decay", "ms", "How long it rings."], ["sweep", "Pitch sweep", "drop", "How far the pitch starts above its note."],
    ["sweep t", "Sweep speed", "raw", "How fast it falls (higher is quicker)."], ["colour", "Click", "pct", "A short tick on the front of the hit."],
    ["shape", "Drive", "pct", "Squashes and warms the hit."]] },
  { blurb: "A short tone with a burst of noise: a snare or a rim.", voice: V(52, 0, 180, 15, 30, 60, 40, 50), c: [
    ["pitch", "Body pitch", "note", "The note of the tone part."], ["decay", "Decay", "ms", "How long the hit rings."],
    ["sweep", "Pitch sweep", "drop", "How far the body falls."], ["sweep t", "Sweep speed", "raw", "How fast it falls."],
    ["colour", "Noise", "pct", "More noise, less body."], ["shape", "Snap", "pct", "More makes the noise stop sooner."],
    ["tone", "Noise tone", "raw", "The noise's high-pass: lower is duller.", { auto: "Default" }]] },
  { blurb: "Ringing metal and hiss: hats, cymbals, bells.", voice: V(60, 0, 60, 10, 12, 50, 60, -1), c: [
    ["pitch", "Tuning", "semi60", "Raises or lowers the metal's ring."], ["decay", "Decay", "ms", "How long it rings. Auto follows Hat tone.", { auto: "Follows Hat tone" }],
    ["colour", "Metal", "pct", "How much ringing, metallic tone."], ["shape", "Noise", "pct", "How much hiss."],
    ["tone", "Brightness", "raw", "The high-pass. Auto follows Hat tone.", { auto: "Follows Hat tone" }]] },
  { blurb: "Two sines, one bending the other: a blip, a clave, a bell.", voice: V(72, 0, 300, 10, 12, 40, 40, -1), c: [
    ["pitch", "Note", "note", "The note."], ["follow", "Follow chord", "onoff", "Moves with the chord's root.", { toggle: true }],
    ["decay", "Decay", "ms", "How long it rings."], ["sweep", "Pitch sweep", "drop", "How far the pitch starts above its note."],
    ["sweep t", "Sweep speed", "raw", "How fast it falls."], ["colour", "Bend", "pct", "How hard one sine bends the other: more is brighter and harsher."],
    ["shape", "Ratio", "ratio4", "The second sine's pitch against the first: whole numbers are bell-like, the rest clangy."]] },
  { blurb: "A sine with some harmonics: a pluck, a mallet, a tom.", voice: V(60, 0, 400, 10, 12, 30, 20, -1), c: [
    ["pitch", "Note", "note", "The note."], ["follow", "Follow chord", "onoff", "Moves with the chord's root.", { toggle: true }],
    ["decay", "Decay", "ms", "How long it rings."], ["sweep", "Pitch sweep", "drop", "How far the pitch starts above its note."],
    ["sweep t", "Sweep speed", "raw", "How fast it falls."], ["colour", "2nd harmonic", "pct", "An octave above, for body."],
    ["shape", "3rd harmonic", "pct", "A twelfth above, for a hollow, woody edge."]] },
  { blurb: "Noise through a narrow band: a shaker, a clap, a breath.", voice: V(60, 0, 150, 10, 12, 40, 0, 55), c: [
    ["decay", "Decay", "ms", "How long it lasts."], ["colour", "Resonance", "pct", "More rings at one pitch; less is plain hiss."],
    ["shape", "Bursts", "bursts", "A clap is several quick bursts: one, two or three."],
    ["tone", "Noise pitch", "raw", "Where the band sits.", { auto: "Default" }]] },
];
// the same for every machine
export const COMMON = [
  ["level", "Level", "pct", "How loud the track is."], ["pan", "Pan", "pan", "Left to right."],
  ["reverb", "Reverb", "pct", "How much goes to the reverb."], ["echo", "Delay", "pct", "How much goes to the echo."],
  ["chokes", "Chokes", "chokes", "A hit on this track cuts another track's ring short (a closed hat shutting the open one)."],
  ["note", "MIDI note", "raw", "The note it sends on channel 10."],
  ["filter", "Filter", "tonefx", "Cut the track's highs (low-pass) or lows (high-pass). 0 is off."],
  ["crush", "Crush", "pct", "Fewer bits and a lower sample rate: the track gets grainy."],
];

// ---- patterns: a step is off, a hit, or an accent
// the Euclidean rings the device makes with Hits: Bjorklund's algorithm, as the firmware's en_euclid (a bit a step, step 1 the low bit)
export function euclid(k, n, rot) {
  if (n <= 0 || n > 32 || k <= 0) return 0;
  if (k > n) k = n;
  const gb = [], gl = [];
  for (let i = 0; i < n; i++) { gb.push(i < k ? 1 : 0); gl.push(1); }
  let ng = n, heads = k, tails = n - k;
  while (tails > 1 && heads > 0) {
    const pairs = Math.min(heads, tails);
    for (let i = 0; i < pairs; i++) { gb[i] |= gb[ng - pairs + i] << gl[i]; gl[i] += gl[ng - pairs + i]; }
    if (heads > tails) { tails = heads - pairs; heads = pairs; } else { tails -= pairs; heads = pairs; }
    ng = heads + tails;
  }
  let m = 0, pos = 0;
  for (let i = 0; i < ng; i++) {
    for (let j = 0; j < gl[i]; j++) if ((gb[i] >> j) & 1) m |= 1 << ((((pos + j + rot) % n) + n) % n);
    pos += gl[i];
  }
  return m;
}
export const allMask = (n) => (1 << n) - 1;
// a track's pattern as the device plays it now (before it varies): {len, hits, acc, custom}. `custom` (true/false) overrides: the
// patterns drawn play when Drum mode is Custom or Hits is 0.
export const isCustom = (val) => val("Drum mode") === 1 || val("Hits") === 0;
export function pattern(val, t, custom = isCustom(val)) {
  const n = val(`T${t} steps`), all = allMask(n);
  if (custom) return { len: n, custom, hits: (val(`T${t} hits lo`) | (val(`T${t} hits hi`) << 8)) & all, acc: (val(`T${t} acc lo`) | (val(`T${t} acc hi`) << 8)) & all };
  const k = Math.floor((val("Hits") * val(`T${t} gen hits`) + 50) / 100);
  const hits = euclid(k, n, val(`T${t} gen turn`));
  return { len: n, custom, hits, acc: hits & -hits };       // the first hit of the bar is the accent
}
// the step a lock is keyed on (firmware amb.h LOCK_KEY): the step, or, with generated patterns and Lock follow, the hit's number in the unturned ring
// (-1: a rest, nothing to lock). The device's Vary can turn the ring in ways this does not see: with Vary above 0 the numbers may differ a little
export function lockStep(val, t, s, follow) {
  if (!follow || isCustom(val)) return s;
  const n = val(`T${t} steps`), k = Math.floor((val("Hits") * val(`T${t} gen hits`) + 50) / 100), base = euclid(k, n, 0), rot = ((val(`T${t} gen turn`) % n) + n) % n;
  const b = (((s - rot) % n) + n) % n;
  if (s >= n || !((base >> b) & 1)) return -1;
  let c = 0; for (let j = 0; j < b; j++) c += (base >> j) & 1;
  return c;
}
// "x" a hit, "X" an accent, anything else a rest -> the two masks
export function fromString(s) { let hits = 0, acc = 0; [...s].slice(0, 16).forEach((c, i) => { if (c === "x" || c === "X") hits |= 1 << i; if (c === "X") acc |= 1 << i; }); return { hits, acc, len: Math.min(s.length, 16) }; }

// ---- the starting kits. Each track: the machine and what differs from its voice (and the track's level, place, sends), and
// optionally a pattern: a string for the drawn one (x hit, X accent), `gen: [hits at Hits 100, turn]` for the generated one.
const T = (machine, o = {}) => ({ machine, ...o });
export const KITS = [
  { name: "Soft pulse", blurb: "The original: a soft thump and two hats.", tracks: [
    T(1, { level: 100, reverb: 10, echo: 0, pattern: "X...x...X...x...", gen: [5, 0], steps: 16 }),
    T(3, { level: 20, pan: 40, reverb: 20, echo: 8, chokes: 3, pattern: "..x...x...x.", gen: [7, 2], steps: 12 }),
    T(3, { decay: -1, level: 14, pan: -30, reverb: 20, echo: 8, pattern: "......x", gen: [3, 3], steps: 7 }),
    T(0), T(0), T(0)] },
  { name: "Deep and dry", blurb: "A low, tight kick, a soft snare and a muted tom. Little reverb.", tracks: [
    T(1, { pitch: 33, decay: 700, sweep: 30, "sweep t": 8, colour: 15, shape: 25, level: 100, reverb: 4, pattern: "X.......x.x.....", gen: [5, 0], steps: 16 }),
    T(3, { pitch: 66, decay: 40, colour: 40, shape: 70, level: 18, pan: 35, reverb: 6, chokes: 3, pattern: "..x...x...x...x.", gen: [7, 2], steps: 16 }),
    T(3, { decay: 180, level: 12, pan: -30, reverb: 8, pattern: ".......x........", gen: [3, 3], steps: 16 }),
    T(2, { pitch: 50, decay: 150, colour: 55, shape: 60, tone: 45, level: 45, reverb: 8, pattern: "....x.......x...", gen: [2, 4], steps: 16 }),
    T(5, { pitch: 45, follow: 1, decay: 320, sweep: 18, "sweep t": 20, colour: 20, shape: 0, level: 50, pan: 20, reverb: 10, pattern: "..............x.", gen: [1, 14], steps: 16 }),
    T(0)] },
  { name: "Glass percussion", blurb: "Tuned, ringing hits that follow the chord. Lots of space.", tracks: [
    T(5, { pitch: 72, follow: 1, decay: 700, colour: 25, shape: 35, level: 55, reverb: 40, echo: 20, pattern: "x..x..x...x..", gen: [5, 0], steps: 13 }),
    T(4, { pitch: 84, decay: 900, colour: 45, shape: 55, level: 35, pan: 40, reverb: 45, echo: 25, pattern: ".x...x...x......", gen: [3, 1], steps: 16 }),
    T(4, { pitch: 96, decay: 120, colour: 30, shape: 80, level: 25, pan: -40, reverb: 30, echo: 15, pattern: "..x.....x..", gen: [4, 2], steps: 11 }),
    T(3, { pitch: 79, decay: 500, colour: 70, shape: 25, tone: 80, level: 14, pan: 25, reverb: 50, pattern: "x.......x.......", gen: [2, 0], steps: 16 }),
    T(5, { pitch: 79, follow: 1, decay: 1200, colour: 10, shape: 0, level: 40, reverb: 45, pattern: "........x.......", gen: [1, 8], steps: 16 }),
    T(0)] },
  { name: "Tonal mallets", blurb: "Four pitched mallets on the chord, each on its own cycle, with a soft kick and a shaker.", tracks: [
    T(5, { pitch: 48, follow: 1, decay: 500, colour: 35, shape: 15, level: 60, pan: -30, reverb: 25, pattern: "x...x.....x.....", gen: [4, 0], steps: 16 }),
    T(5, { pitch: 55, follow: 1, decay: 420, colour: 35, shape: 15, level: 55, pan: -10, reverb: 25, pattern: "..x.....x...", gen: [3, 1], steps: 12 }),
    T(5, { pitch: 60, follow: 1, decay: 360, colour: 35, shape: 15, level: 55, pan: 10, reverb: 25, pattern: "x....x..x.", gen: [4, 2], steps: 10 }),
    T(5, { pitch: 67, follow: 1, decay: 300, colour: 35, shape: 15, level: 50, pan: 30, reverb: 25, pattern: "..x...x", gen: [3, 3], steps: 7 }),
    T(1, { pitch: 36, follow: 1, decay: 350, level: 50, reverb: 10, pattern: "X.......", gen: [1, 0], steps: 8 }),
    T(6, { decay: 60, colour: 20, shape: 0, tone: 80, level: 20, pan: 25, reverb: 15, pattern: "..x...x.", gen: [2, 2], steps: 8 })] },
  { name: "Dusty clap", blurb: "A low kick, a layered clap, a hat, a shaker, a snare and a rim.", tracks: [
    T(1, { pitch: 38, decay: 300, sweep: 18, colour: 40, shape: 30, level: 90, reverb: 8, pattern: "X.....x...x.....", gen: [5, 0], steps: 16 }),
    T(6, { decay: 220, colour: 45, shape: 70, tone: 55, level: 55, reverb: 30, echo: 12, pattern: "....x.......x...", gen: [2, 4], steps: 16 }),
    T(3, { decay: 50, level: 18, pan: 40, reverb: 15, pattern: "..x...x...x...x.", gen: [7, 2], steps: 16 }),
    T(6, { decay: 70, colour: 20, shape: 0, tone: 85, level: 22, pan: 30, reverb: 15, pattern: "x.x.x.x.x.x.x.xx", gen: [9, 0], steps: 16 }),
    T(2, { pitch: 55, decay: 120, colour: 50, shape: 70, level: 30, reverb: 20, pattern: ".......x.......x", gen: [2, 7], steps: 16 }),
    T(5, { pitch: 76, decay: 40, colour: 40, shape: 40, level: 30, pan: -25, reverb: 12, pattern: "..x....x........", gen: [2, 2], steps: 16 })] },
  { name: "Minimal", blurb: "A thump and one hat. Nothing else.", tracks: [
    T(1, { level: 100, reverb: 10, pattern: "X.......x.......", gen: [2, 0], steps: 16 }),
    T(3, { level: 20, pan: 40, reverb: 20, echo: 8, pattern: "..x...x...x...x.", gen: [4, 2], steps: 16 }),
    T(0), T(0), T(0), T(0)] },
];
const SOUND_DEFAULTS = { level: 60, pan: 0, reverb: 15, echo: 5, chokes: 0 };
// a kit's settings as [[name, value] ...]: the sounds always, the patterns if asked
export function kitSettings(kit, withPatterns) {
  const out = [];
  kit.tracks.forEach((tr, i) => {
    const t = i + 1, o = { ...SOUND_DEFAULTS, note: TRACK_NOTE[i], ...(MACHINE_INFO[tr.machine].voice || {}), ...tr };
    out.push([`T${t} machine`, tr.machine]);
    if (!tr.machine) return;
    for (const f of ["pitch", "follow", "decay", "sweep", "sweep t", "colour", "shape", "tone", "level", "pan", "reverb", "echo", "chokes", "note"]) out.push([`T${t} ${f}`, o[f] ?? 0]);
    if (withPatterns && tr.pattern) {
      const p = fromString(tr.pattern);
      out.push([`T${t} steps`, tr.steps ?? p.len], [`T${t} hits lo`, p.hits & 255], [`T${t} hits hi`, p.hits >> 8], [`T${t} acc lo`, p.acc & 255], [`T${t} acc hi`, p.acc >> 8]);
      if (tr.gen) out.push([`T${t} gen hits`, tr.gen[0]], [`T${t} gen turn`, tr.gen[1]]);
    }
  });
  return out;
}
// the voice a track gets when you pick a machine (the sound only: its level, place, sends, choke, note and pattern stay)
export const voiceSettings = (t, m) => Object.entries(MACHINE_INFO[m].voice || {}).map(([f, v]) => [`T${t} ${f}`, v]);

// ---- the page: the mode, the step grid, the starting kits, and the sound of the selected track.
// `a`: { el, icon, put, val, reg, control, scoped, audition } from editor.js
export function renderKit(host, a) {
  const { el, icon, put, val, reg } = a;
  let sel = 1, dispose = null;
  const heads = [];
  host.classList.add("kit");
  const writeMasks = (t, hits, acc) => { put(`T${t} hits lo`, hits & 255); put(`T${t} hits hi`, hits >> 8); put(`T${t} acc lo`, acc & 255); put(`T${t} acc hi`, acc >> 8); };
  const copyGenerated = () => { put("Drum mode", 1); for (let t = 1; t <= NTRACKS; t++) { const p = pattern(val, t, false); writeMasks(t, p.hits, p.acc); } };

  // the mode
  const top = el("div", "kit-top"), tg = el("span", "tg");
  const modeBtns = ["Generated", "Custom"].map((n, k) => { const b = el("button", "", n); b.type = "button";
    b.onclick = () => { put("Drum mode", k); if (!k && val("Hits") === 0) put("Hits", 35); }; tg.append(b); return b; });
  const newB = el("button", "quiet", icon("dice", 14) + "New pattern");
  newB.type = "button"; newB.title = "Makes new patterns for every track that is on: steps, hits and turn drawn from its machine. Undo brings the old ones back. (The panel's SEL does this too.)";
  newB.onclick = () => a.regen && a.regen(); newB.hidden = !a.regen;
  const note = el("span", "kit-note");
  const copyB = el("button", "quiet", icon("load", 14) + "Copy generated into custom"), clearB = el("button", "quiet", icon("reset", 14) + "Clear custom");
  copyB.type = clearB.type = "button";
  copyB.title = "Writes the rings you see into the drawn patterns, so you can change them. The device then plays them as drawn.";
  clearB.title = "Empties every drawn pattern.";
  copyB.onclick = copyGenerated;
  clearB.onclick = () => { put("Drum mode", 1); for (let t = 1; t <= NTRACKS; t++) writeMasks(t, 0, 0); };
  top.append(tg, newB, copyB, clearB, note); host.append(top);
  if (a.regen) { const v = a.control({ n: "Drum vary", l: "Vary", f: "pct", h: "How much the generated patterns change bar by bar. 0 holds still." }, "--pulse"); v.classList.add("kit-vary"); host.append(v); }
  const modeDraw = () => { const c = isCustom(val); modeBtns.forEach((b, k) => b.setAttribute("aria-pressed", String(c === !!k)));
    note.textContent = c ? (val("Drum mode") === 1 ? "Playing the patterns you draw. Hits does nothing here." : "Hits is 0: playing the patterns you draw. Raise Hits for generated ones.") : "The device makes the rings from Hits and varies them as it plays. Click a step to draw your own."; };
  reg("Drum mode", modeDraw); reg("Hits", modeDraw);

  // step locks (firmware protocol 5): a step with a sound of its own has a mark; a right-click (a long press on a touch screen) opens its page
  const L = a.locks, draws = [];
  const follow = () => !!L && val("Lock follow") === 1;
  const keyStep = (t, s) => lockStep(val, t, s, follow());
  const stepLocks = (t, s) => { const ks = keyStep(t, s); return ks < 0 ? [] : [...L.map].filter(([k]) => (k >> 9) === t - 1 && ((k >> 5) & 15) === ks); };
  let pop = null;
  if (L) L.sub(() => { if (!host.isConnected) return false; draws.forEach((f) => f()); if (pop) pop.sync(); return true; });

  // the grid: a row a track
  const grid = el("div", "kit-grid");
  for (let t = 1; t <= NTRACKS; t++) {
    const row = el("div", "kit-row"), head = el("button", "kit-head"), cs = [], steps = el("div", "kit-steps");
    head.type = "button"; head.onclick = () => { sel = t; drawSel(); soundCard(); };
    const mute = el("button", "kit-mute"); mute.type = "button"; mute.title = "Mute this track (on the FM-1: hold EDIT and press its top-row key). Not saved with the piece.";
    mute.onclick = () => put(`T${t} mute`, val(`T${t} mute`) ? 0 : 1);
    for (let s = 0; s < 16; s++) {
      const b = el("button", "kit-cell"); b.type = "button"; b.setAttribute("aria-label", `Track ${t} step ${s + 1}`);
      b.onclick = () => {
        if (val("Drum mode") !== 1) copyGenerated();      // drawing starts from what you see
        const p = pattern(val, t), bit = 1 << s;
        if (s >= p.len) return;
        let hits = p.hits, acc = p.acc;
        if (!(hits & bit)) hits |= bit; else if (!(acc & bit)) acc |= bit; else { hits &= ~bit; acc &= ~bit; if (L) { const l = stepLocks(t, s); if (l.length) L.set(l.map(([k]) => [k, LOCK_NONE])); } }   // (a step turned off has no locks, as on the panel)
        writeMasks(t, hits, acc);
      };
      if (L) {
        b.oncontextmenu = (e) => { e.preventDefault(); openPop(t, s); };
        let timer = 0, long = false;
        b.addEventListener("pointerdown", (e) => { if (e.pointerType === "mouse") return; long = false; timer = setTimeout(() => { long = true; openPop(t, s); }, 500); });
        for (const ev of ["pointerup", "pointercancel", "pointerleave"]) b.addEventListener(ev, () => clearTimeout(timer));
        b.addEventListener("click", (e) => { if (long) { e.stopImmediatePropagation(); long = false; } }, true);
      }
      cs.push(b); steps.append(b);
    }
    const len = el("div", "kit-len"), minus = el("button", "", "−"), plus = el("button", "", "+"), n = el("output");
    minus.type = plus.type = "button"; minus.title = "Fewer steps"; plus.title = "More steps (up to 16)";
    minus.onclick = () => put(`T${t} steps`, Math.max(1, val(`T${t} steps`) - 1));
    plus.onclick = () => put(`T${t} steps`, Math.min(16, val(`T${t} steps`) + 1));
    len.append(minus, n, plus);
    row.append(head, steps, len, mute); grid.append(row); heads[t] = head;
    const draw = () => {
      const p = pattern(val, t), m = val(`T${t} machine`);
      row.classList.toggle("off", m === 0); row.classList.toggle("ro", !p.custom);
      cs.forEach((b, s) => { const hit = (p.hits >> s) & 1, ac = (p.acc >> s) & 1; b.dataset.s = s >= p.len ? "x" : hit ? (ac ? "2" : "1") : "0"; b.disabled = s >= p.len; b.classList.toggle("beat", s % 4 === 0);
        b.classList.toggle("locked", !!L && s < p.len && stepLocks(t, s).length > 0); });
      n.textContent = p.len + (p.len === 1 ? " step" : " steps");
      head.innerHTML = icon(MACH_ICON[m], 18) + `<b>${t}</b><span>${MACHINES[m]}</span>`;
      const muted = val(`T${t} mute`) === 1; mute.innerHTML = icon(muted ? "muted" : "speaker", 15); mute.setAttribute("aria-pressed", String(muted));
    };
    draws.push(draw);
    for (const f of ["machine", "steps", "hits lo", "hits hi", "acc lo", "acc hi", "gen hits", "gen turn", "mute"]) reg(`T${t} ${f}`, draw);
    reg("Drum mode", draw); reg("Hits", draw); if (L) reg("Lock follow", draw);
  }
  host.append(grid);
  // a step's page: the sound it plays with, as locks over the track's own (Track: not locked)
  function openPop(t, s) {
    if (pop) pop.el.remove();
    const el0 = el("section", "card kit-pop"), ks = keyStep(t, s);
    el0.style.setProperty("--c", "var(--pulse)");
    if (ks < 0) { pop = null; return; }                // (a rest of a generated pattern with Lock follow: no hit, nothing to lock)
    const rows = [], key = (f) => lockKey(t - 1, ks, LF[f]);
    const head = el("h3", "", `<span>Track ${t}, step ${s + 1}</span>`), close = el("button", "quiet", "Close"), clear = el("button", "quiet", "Clear step locks");
    close.type = clear.type = "button"; close.onclick = () => { el0.remove(); pop = null; };
    clear.onclick = () => { const l = stepLocks(t, s); if (l.length) L.set(l.map(([k]) => [k, LOCK_NONE])); };
    head.append(clear, close); el0.append(head, el("p", "help", follow() ? "Locks follow the hits: this lock stays with this hit when the pattern turns." : "These apply to this step only. Anything left on Track plays as the track does."));
    const mk = (f, label, lo, hi, fmt, help, base, showBase = true) => {
      const row = el("label", "row"), lab = el("span", "lab", label), r = el("input"), out = el("output"), x = el("button", "quiet", "Track");
      r.type = "range"; r.min = lo; r.max = hi; row.title = help || ""; x.type = "button"; x.title = "Use the track's own";
      r.oninput = () => L.set([[key(f), +r.value]]); x.onclick = () => L.set([[key(f), LOCK_NONE]]);
      row.append(lab, r, out, x);
      rows.push(() => { const v = L.map.get(key(f)), b = base(); r.value = v === undefined ? b : v; const shown = v === undefined ? b : v; out.textContent = v === undefined && !showBase ? "Track" : (v === undefined ? "Track · " : "") + (shown < 0 ? "Auto" : (FMT[fmt] || FMT.raw)(shown)); row.classList.toggle("changed", v !== undefined); x.hidden = v === undefined; });
      return row;
    };
    const build = () => {
      for (const n of [...el0.querySelectorAll(".row, .sep")]) n.remove(); rows.length = 0;
      const mlock = L.map.get(key("machine")), m = mlock === undefined ? val(`T${t} machine`) : mlock;
      const mrow = el("label", "row"), sel = el("select"), mx = el("button", "quiet", "Track");
      mrow.append(el("span", "lab", "Machine"), sel, mx); sel.append(new Option("Track's own", ""), ...MACHINES.map((nm, k) => new Option(nm, k))); mx.type = "button"; mx.hidden = mlock === undefined;
      sel.onchange = async () => { await L.set([[key("machine"), sel.value === "" ? LOCK_NONE : +sel.value]]); build(); }; mx.onclick = async () => { await L.set([[key("machine"), LOCK_NONE]]); build(); };
      rows.push(() => { sel.value = mlock === undefined ? "" : String(mlock); });
      el0.append(mrow);
      for (const [f, label, fmt, help] of MACHINE_INFO[m].c) {
        if (f === "follow") continue;
        const q = L.range(`T${t} ${f}`); el0.append(mk(f, label, q.lo, q.hi, fmt, help, () => val(`T${t} ${f}`)));
      }
      el0.append(el("div", "sep"), mk("velocity", "Level", 1, 100, "pct", "How hard this step hits (instead of a plain hit or an accent).", () => 80, false),
        mk("chance", "Chance", 0, 100, "pct", "How likely this step is to play.", () => 100, false));
      rows.forEach((f) => f());
    };
    pop = { el: el0, sync() { const m = L.map.get(key("machine")); if (m !== (this.m ?? undefined) ) { this.m = m; build(); } else rows.forEach((f) => f()); } };
    pop.m = L.map.get(key("machine"));
    build(); grid.after(el0); el0.scrollIntoView({ block: "nearest" });
  }
  const drawSel = () => heads.forEach((h, t) => h && h.setAttribute("aria-current", String(t === sel)));

  // the starting kits
  const kits = el("div", "kit-kits"), wp = el("label", "auto", "<input type=checkbox checked> and their patterns");
  kits.append(el("span", "kit-lab", "Kit presets"));
  for (const k of KITS) {
    const b = el("button", "quiet", k.name); b.type = "button"; b.title = k.blurb;
    b.onclick = () => { for (const [n, v] of kitSettings(k, wp.querySelector("input").checked)) put(n, v); };
    kits.append(b);
  }
  kits.append(wp); host.append(kits);

  // the sound of the selected track: its machine, then what that machine's settings are
  const snd = el("section", "card kit-sound"); host.append(snd);
  function soundCard() {
    if (dispose) dispose();
    dispose = a.scoped(() => {
      const t = sel, m = val(`T${t} machine`), info = MACHINE_INFO[m];
      snd.textContent = ""; snd.style.setProperty("--c", "var(--pulse)");
      const h = el("h3", "", `<span>Track ${t}: ${MACHINES[m]}</span>`), audition = el("button", "quiet", icon("play", 14) + "Audition");
      audition.type = "button"; audition.title = "Plays one hit of this track on the device."; audition.onclick = () => a.audition(t - 1);
      h.append(audition); snd.append(h, el("p", "help", info.blurb));
      const pick = el("div", "machines");
      MACHINES.forEach((nm, k) => {
        const b = el("button", "", icon(MACH_ICON[k], 18) + `<span>${nm}</span>`); b.type = "button"; b.setAttribute("aria-pressed", String(k === m)); b.title = MACHINE_INFO[k].blurb;
        b.onclick = () => { if (k === m) return; put(`T${t} machine`, k); for (const [n, v] of voiceSettings(t, k)) put(n, v); };
        pick.append(b);
      });
      snd.append(pick);
      if (a.voices) {                                  // a voice of the library: its sound copied into this track
        const row = el("label", "row voice"), sel = el("select"); row.style.setProperty("--c", "var(--pulse)");
        row.append(el("span", "lab", "Preset"), sel); snd.append(row);
        a.voices(3).then((names) => { sel.append(new Option("Choose…", ""), ...names.map((n, k) => new Option(n, k)));
          sel.onchange = async () => { if (sel.value !== "") { await a.takeVoice(3, +sel.value, t - 1); sel.value = ""; } }; }).catch(() => row.remove());
      }
      if (a.userRow) snd.append(a.userRow(3, t - 1, "--pulse", () => { a.forgetVoices(3); soundCard(); }));
      for (const [f, l, fmt, help, o] of info.c) snd.append(a.control({ n: `T${t} ${f}`, l, f: fmt, h: help, o }, "--pulse"));
      if (m) { snd.append(el("div", "sep")); for (const [f, l, fmt, help, o] of COMMON) snd.append(a.control({ n: `T${t} ${f}`, l, f: fmt, h: help, o }, "--pulse")); }
    });
  }
  // the card is rebuilt when the selected track's machine changes
  for (let t = 1; t <= NTRACKS; t++) { let first = true; reg(`T${t} machine`, () => { if (first) { first = false; return; } if (t === sel) soundCard(); }); }
  drawSel(); soundCard();
}
