// SPDX-License-Identifier: MPL-2.0
// The editor's page: the layers and cards from layout.js, drawn from the device's own table; a change goes out as SysEx SET;
// what the panel changes comes back and moves the controls. Patches to and from JSON.
import * as P from "./proto.js";
import { startMandala, setBackdrop } from "./mandala.js";
import { Sim, Native, App, connect, readTable, readValues } from "./device.js";
import { Twin } from "./twin.js";
import { Listener, NativeListener, STEM_CHANNELS } from "./listen.js";
import { LAYERS, LOOPS, MUTES, LEVELS, FMT, CHOICE, others, KIT_NAMES } from "./layout.js";
import { renderKit, MACHINES } from "./kit.js";
import { History } from "./history.js";
import { icon } from "./icons.js";
import { osc, osc1 } from "./wave.js";

const $ = (s) => document.querySelector(s);
const COLOR = { song: "--song", pad: "--pad", lead: "--bells", bass: "--bass", drums: "--pulse", fx: "--space", setup: "--device", other: "--other" };
let dev = null, table = null, by = new Map(), vals = [], refresh = new Map(), pending = new Map(), timer = 0, current = "song";
let muteUser = [0, 0, 0, 0], solo = -1, untrackedSet = new Set();

const el = (tag, cls, html) => { const e = document.createElement(tag); if (cls) e.className = cls; if (html != null) e.innerHTML = html; return e; };
const status = (t, bad) => { const e = $("#status"); e.textContent = t; e.className = bad ? "bad" : ""; };
const text = (name, v) => { const p = by.get(name); return (FMT[p.fmt] || FMT.raw)(v); };

// ---- undo: each change by the user is a step; changes made close together (one drag) are one; a command the device runs (a voice,
// new patterns) is one, found by reading the settings back (history.js). The mixer's mutes are the session's, not the patch's.
const hist = new History();
let replaying = false;
const untracked = () => new Set([...MUTES.map(([n]) => by.get(n)?.i), by.get("Stutter")?.i]);
const note = (i, old) => { if (!replaying) { hist.note(i, old, performance.now()); undoUi(); } };
function undoUi() { $("#undo").disabled = !hist.canUndo; $("#redo").disabled = !hist.canRedo; }
function step(redoing) {
  const was = (redoing ? hist.redo : hist.undo).call(hist, (i) => vals[i]);
  if (!was) return;
  replaying = true; for (const [i, v] of was) setValue(i, v, true); replaying = false; undoUi();
  status((redoing ? "Redone" : "Undone") + `: ${was.size} setting${was.size === 1 ? "" : "s"}.`);
}
const undo = () => step(false), redo = () => step(true);
function clearHistory() { hist.clear(); undoUi(); }
// run a command on the device that changes settings it does not tell us of: read them all back, and make the difference one step
async function command(frame) {
  const before = vals.slice(), skip = untracked();
  const r = P.parse(await dev.ask(frame));
  if (!r || r.cmd === "error") throw new Error("The device did not take that" + (r ? " (error " + r.code + ")" : "") + ".");
  const now = await readValues(dev, table.params.length, table.version), was = new Map();
  now.forEach((v, i) => { if (v !== before[i] && !skip.has(i)) was.set(i, before[i]); });
  replaying = true; now.forEach((v, i) => { if (v !== vals[i]) setValue(i, v, false); }); replaying = false;
  hist.push(was); undoUi();
  return r;
}
const regen = () => command(P.regen()).then(() => status("New patterns.")).catch((e) => status(e.message, true));
const libs = new Map();                                      // the voice library's names, a kind at a time
async function voiceList(kind) {
  if (!libs.has(kind)) {
    const names = []; let total = 1;
    while (names.length < total) {
      const r = P.parse(await dev.ask(P.voices(kind, names.length)));
      if (!r || r.cmd !== "voices" || !r.names.length) throw new Error("The device sent no voices.");
      total = r.total; names.push(...r.names);
    }
    libs.set(kind, names);
  }
  return libs.get(kind);
}
const takeVoice = (kind, entry, track = 0) => command(P.voice(kind, entry, track)).catch((e) => status(e.message, true));

function flush() {
  timer = 0;
  const pairs = [...pending]; pending.clear();
  for (const f of P.setMany(pairs)) dev.ask(f).catch((e) => status("The device did not answer: " + e.message, true));
}
function setValue(i, v, fromUser) {
  const p = table.params[i];
  v = Math.min(Math.max(Math.round(v), p.lo), p.hi);
  if (fromUser && v !== vals[i] && !untrackedSet.has(i)) note(i, vals[i]);
  vals[i] = v;
  for (const f of refresh.get(i) || []) f(v);
  if (fromUser) { pending.set(i, v); if (!timer) timer = setTimeout(flush, 30); }
  if (p.name === "Visual") setBackdrop(v);
  if (p.name === "USB audio") { listenUi(); if (fromUser) usbReenumerates(); }
}
const val = (name) => vals[by.get(name).i];
const put = (name, v) => setValue(by.get(name).i, v, true);
let regScope = null;                                   // while a part of a card is built, its refreshers are noted so it can be dropped
const reg = (name, f) => { const i = by.get(name).i; if (!refresh.has(i)) refresh.set(i, []); refresh.get(i).push(f); if (regScope) regScope.push([i, f]); f(vals[i]); };
function scoped(build) {                               // build() draws something; the returned function forgets its refreshers
  const list = []; regScope = list;
  try { build(); } finally { regScope = null; }
  return () => list.forEach(([i, f]) => refresh.set(i, (refresh.get(i) || []).filter((g) => g !== f)));
}
const audition = (track) => dev.ask(P.trig(track, 100)).catch((e) => status("The device did not answer: " + e.message, true));

// ---- controls
function control(d, color) {
  const p = by.get(d.n); p.fmt = d.f;
  const row = el("label", "row"); row.style.setProperty("--c", `var(${color})`);
  row.title = (p.i < table.nrecipe ? "On the panel" : "Editor only") + (p.cc >= 0 ? ", CC " + p.cc : ", NRPN " + (p.i >> 7) + "/" + (p.i & 127)) + ". Double-click to reset.";
  const l = el("span", "l"); l.append(el("i"), document.createTextNode(d.l));
  if (d.h) l.title = d.h;
  const out = el("output");
  const opt = d.o || {};
  if (opt.toggle) {
    const tg = el("span", "tg"), names = opt.names || (d.f === "tone" ? ["FM keys", "Formant"] : ["Off", "On"]);
    const bs = names.map((nm, k) => { const b = el("button", "", nm); b.type = "button"; b.onclick = (e) => { e.preventDefault(); put(d.n, k); }; tg.append(b); return b; });
    row.append(l, tg);
    reg(d.n, (v) => { bs.forEach((b, k) => b.setAttribute("aria-pressed", String(v === k))); row.classList.toggle("changed", v !== p.def); });
  } else if (opt.mask) {                          // a set of bits, one button each (the drum tracks that take the stutter)
    const tg = el("span", "tg"), bs = (opt.mask === 3 ? ["Pad", "Lead", "Bass"] : [1, 2, 3, 4, 5, 6]).map((nm, k) => { const b = el("button", "", String(nm)); b.type = "button"; b.onclick = (ev) => { ev.preventDefault(); put(d.n, val(d.n) ^ (1 << k)); }; tg.append(b); return b; });
    row.append(l, tg);
    reg(d.n, (v) => { bs.forEach((b, k) => b.setAttribute("aria-pressed", String(!!(v >> k & 1)))); row.classList.toggle("changed", v !== p.def); });
  } else if (CHOICE[d.f]) {
    const sel = el("select"); CHOICE[d.f].forEach((nm, k) => { const o = el("option", "", nm); o.value = k; sel.append(o); });
    sel.onchange = () => put(d.n, +sel.value);
    row.append(l, sel, out);
    reg(d.n, (v) => { sel.value = v; row.classList.toggle("changed", v !== p.def); });
  } else {
    const r = el("input"); r.type = "range"; r.step = 1; r.min = opt.auto ? p.lo + 1 : p.lo; r.max = p.hi;
    r.oninput = () => put(d.n, +r.value);
    row.append(l, r, out);
    let auto, memo = Math.round((p.lo + 1 + p.hi) / 2);
    if (opt.auto) {
      auto = el("label", "auto", "<input type=checkbox> Auto");
      auto.querySelector("input").onchange = (e) => put(d.n, e.target.checked ? p.lo : memo);
      l.append(auto); l.style.flexWrap = "wrap";
    }
    reg(d.n, (v) => {
      const isAuto = opt.auto && v === p.lo;
      if (opt.auto) { auto.querySelector("input").checked = isAuto; r.disabled = isAuto; if (!isAuto) memo = v; }
      r.value = isAuto ? memo : v; out.textContent = isAuto ? (typeof opt.auto === "string" ? opt.auto : "Follows Size") : FMT[d.f](v);
      row.classList.toggle("changed", v !== p.def);
    });
  }
  row.ondblclick = () => put(d.n, p.def);
  return row;
}

function scopeCanvas(kind, color) {                 // the bass oscillators' waves, drawn as the firmware makes them, redrawn as a setting moves
  const cv = el("canvas", "scope"); cv.width = 520; cv.height = 96; cv.style.color = `var(${color})`;
  cv.setAttribute("role", "img"); cv.setAttribute("aria-label", kind === "osc1" ? "The first oscillator's wave" : "The second oscillator's wave");
  const draw = () => {
    const g = cv.getContext("2d"), W = cv.width, H = cv.height, css = getComputedStyle(cv), line = css.color, dim = css.getPropertyValue("--line") || "#8886";
    g.clearRect(0, 0, W, H); g.strokeStyle = dim; g.lineWidth = 1; g.beginPath(); g.moveTo(0, H / 2); g.lineTo(W, H / 2); g.stroke();
    const trace = (f, cycles, a, w) => { g.globalAlpha = a; g.strokeStyle = line; g.lineWidth = w; g.beginPath(); for (let x = 0; x <= W; x++) { const y = H / 2 - f((x / W) * cycles) * (H * 0.4); x ? g.lineTo(x, y) : g.moveTo(x, y); } g.stroke(); g.globalAlpha = 1; };
    if (kind === "osc1") {
      const lv = val("Bass sine") / 100, sb = val("Bass sub") / 100, hm = val("Bass 2nd") / 100, nrm = Math.max(0.2, lv + sb + hm);
      trace((t) => osc1(t, val("Bass wave"), val("Osc1 warp"), lv, sb, hm) / nrm, 2, 1, 2);
    } else {
      const det = val("Osc detune") / 2400, f2 = 2 ** (val("Osc2 oct") + det), f1 = 2 ** -det, on = val("Osc2 level") > 0;
      trace((t) => osc(t * f1, val("Bass wave") * 100, val("Osc1 warp")), 2, 0.3, 1);          // the first one, faint, for company
      trace((t) => osc(t * f2, val("Osc2 shape"), val("Osc2 warp")), 2, on ? 1 : 0.35, 2);
    }
  };
  for (const n of kind === "osc1" ? ["Bass wave", "Osc1 warp", "Bass sine", "Bass sub", "Bass 2nd"] : ["Bass wave", "Osc1 warp", "Osc2 shape", "Osc2 warp", "Osc2 oct", "Osc detune", "Osc2 level"]) reg(n, draw);
  requestAnimationFrame(draw);                       // once it is on the page: its colours are known
  return cv;
}

function envelope(card) {                           // the pad's breath: rise, hold, fall
  const NS = "http://www.w3.org/2000/svg", s = document.createElementNS(NS, "svg"), pl = document.createElementNS(NS, "polyline");
  s.setAttribute("viewBox", "0 0 100 40"); s.setAttribute("preserveAspectRatio", "none"); s.classList.add("env"); s.append(pl);
  const draw = () => { const a = val("Pad rise"), b = val("Pad hang"), c = val("Pad fall"); pl.setAttribute("points", `0,38 ${a},3 ${b},3 ${c},38 100,38 100,38`); };
  for (const n of ["Pad rise", "Pad hang", "Pad fall"]) reg(n, draw);
  card.insertBefore(s, card.children[2] || null);
}

function loopTable(color) {
  const t = el("table", "loops"), head = el("tr", "", "<th></th>" + [1, 2, 3, 4].map((i) => `<th>Lane ${i}</th>`).join(""));
  t.append(head);
  for (const [pat, label, f] of LOOPS) {
    const tr = el("tr"); tr.append(el("td", "", label));
    for (let n = 1; n <= 4; n++) {
      const name = pat.replace("{n}", n), p = by.get(name), td = el("td"), r = el("input"), o = el("output");
      r.type = "range"; r.min = p.lo; r.max = p.hi; r.step = 1; r.title = name; r.oninput = () => put(name, +r.value); td.ondblclick = () => put(name, p.def);
      td.append(r, o); tr.append(td);
      reg(name, (v) => { r.value = v; o.textContent = FMT[f](v); });
    }
    t.append(tr);
  }
  return t;
}

const version3 = () => table.version >= 3;
const version4 = () => table.version >= 4;
const version5 = () => table.version >= 5;
// the step locks of the piece playing (firmware protocol 5): key -> value; the kit's grid and a step's page draw from it and set through it
const locks = new Map(), lockSubs = new Set();
function applyLocks(m) { const r = P.parse(m); if (!r || r.cmd !== "locks") return; locks.clear(); for (const [k, v] of r.locks) locks.set(k, v); for (const f of [...lockSubs]) if (f() === false) lockSubs.delete(f); }
const loadLocks = () => dev.ask(P.locks()).then(applyLocks).catch(() => {});
async function setLocks(pairs) { for (let k = 0; k < pairs.length; k += P.LOCK_SET_MAX) { try { applyLocks(await dev.ask(P.lockSet(pairs.slice(k, k + P.LOCK_SET_MAX)))); } catch (e) { status("The device did not answer: " + e.message, true); } } }
// "My sounds" for a layer (kind 0 pad, 1 lead, 2 bass, 3 a drum track): the sound as it is now saved in the device under a name (new, or over
// the one chosen), or a saved one chosen, renamed, deleted. onChange: the lists that name them are drawn again
function userRow(kind, track, color, onChange = () => {}) {
  const box = el("div", "usounds"); box.style.setProperty("--c", `var(${color})`);
  const sel = el("select"), name = el("input"), btn = (t, h) => { const b = el("button", "quiet", t); b.type = "button"; b.title = h; return b; };
  const save = btn("Save as new", "Keeps this sound in the device under the name, as a voice for the pad, lead, bass or a drum track."),
    over = btn("Save over", "Replaces the chosen sound with this one."), ren = btn("Rename", "Gives the chosen sound the name."), del = btn("Delete", "Takes the chosen sound out of the device.");
  name.placeholder = "Name (11 letters)"; name.maxLength = 11; name.setAttribute("aria-label", "Name for the sound");
  let list = [];
  const ask = async (f, ok) => {
    try { const r = P.parse(await dev.ask(f)); if (!r || r.cmd === "error") throw new Error(r && r.code === 4 ? "The device has no room for another sound." : r && r.code === 5 ? "The flash would not take it." : "The device did not take that.");
      libs.delete(kind); await load(); onChange(); status(ok); } catch (e) { status(e.message, true); }
  };
  const chosen = () => list.find((u) => String(u.id) === sel.value);
  function update() {
    const u = chosen(), nm = name.value.trim();
    save.disabled = !nm; over.disabled = !u || !nm; ren.disabled = !u || !nm; del.disabled = !u;
  }
  async function load() {
    const r = P.parse(await dev.ask(P.usounds(kind))); list = r && r.cmd === "usounds" ? r.sounds : [];
    const keep = sel.value; sel.textContent = "";
    sel.append(new Option(list.length ? "My sounds…" : "None saved yet", ""), ...list.map((u) => new Option(u.name, u.id)));
    if (list.some((u) => String(u.id) === keep)) sel.value = keep;
    update();
  }
  sel.onchange = async () => { const k = list.findIndex((u) => String(u.id) === sel.value); if (k >= 0) { name.value = list[k].name; await takeVoice(kind, k, track); } update(); };
  name.oninput = update;
  save.onclick = () => ask(P.usave(kind, track, null, name.value.trim()), "Saved " + name.value.trim() + ".");
  over.onclick = () => ask(P.usave(kind, track, chosen().id, name.value.trim()), "Saved over " + name.value.trim() + ".");
  ren.onclick = () => ask(P.uname(kind, chosen().id, name.value.trim()), "Renamed.");
  del.onclick = () => ask(P.udel(kind, chosen().id), "Deleted.");
  const top = el("label", "row voice"); top.style.setProperty("--c", `var(${color})`);
  top.title = "Sounds you made and kept in the device. Choosing one puts it into this layer; they also come first in the Preset list and on the panel's Voice knob.";
  top.append(el("span", "lab", "My sounds"), sel);
  const low = el("div", "usave"); low.append(name, save, over, ren, del);
  box.append(top, low); load().catch(() => box.remove()); update();
  return box;
}
// a "Preset" menu for a layer (kind 0 pad, 1 lead, 2 bass): choosing one copies that sound into the layer
function voiceSelect(kind, track, color) {
  const row = el("label", "row voice"), sel = el("select"); row.style.setProperty("--c", `var(${color})`);
  row.title = "The voices of all eight patches. Choosing one copies its sound settings here (the level stays). You can undo it.";
  row.append(el("span", "lab", "Preset"), sel);
  const fill = () => voiceList(kind).then((names) => {
    sel.textContent = ""; sel.append(new Option("Choose…", ""), ...names.map((n, k) => new Option(n, k)));
    sel.onchange = async () => { if (sel.value === "") return; await takeVoice(kind, +sel.value, track); sel.value = ""; };
  }).catch(() => row.remove());
  row.refill = fill; fill();
  return row;
}

function holdButton(name, color) {                  // a momentary switch: on while the button is held
  const b = el("button", "hold", "Hold to " + name.toLowerCase()); b.type = "button"; b.style.setProperty("--c", `var(${color})`);
  const set = (v) => { if (val(name) !== v) put(name, v); };
  b.onpointerdown = (e) => { b.setPointerCapture(e.pointerId); set(1); };
  for (const ev of ["pointerup", "pointercancel", "lostpointercapture"]) b.addEventListener(ev, () => set(0));
  b.onkeydown = (e) => { if ((e.key === " " || e.key === "Enter") && !e.repeat) { e.preventDefault(); set(1); } };
  b.onkeyup = (e) => { if (e.key === " " || e.key === "Enter") set(0); };
  b.onblur = () => set(0);
  reg(name, (v) => b.setAttribute("aria-pressed", String(!!v)));
  return b;
}

function card(L, k) {
  const color = COLOR[L.id], c = el("section", "card"); c.style.setProperty("--c", `var(${color})`); if (k.depth === "play") c.classList.add("play");
  const h = el("h3", "", `<span>${k.t}</span>`), rb = el("button", "", icon("reset", 14)); rb.title = "Reset this card to the defaults"; rb.type = "button";
  const names = (k.kit ? KIT_NAMES : k.c.map((x) => x.n)).concat(k.loops ? LOOPS.flatMap(([t]) => [1, 2, 3, 4].map((i) => t.replace("{n}", i))) : []);
  rb.onclick = () => names.forEach((n) => put(n, by.get(n).def));
  h.append(rb); c.append(h);
  if (k.h) c.append(el("p", "help", k.h));
  if (k.kit && !by.has("Drum mode")) { c.append(el("p", "help", "This firmware has no drum kit. Install the latest KHR-1 firmware to use it.")); return c; }
  if (k.kit) { c.classList.add("wide"); renderKit(c, { el, icon, put, val, reg, control, scoped, audition, regen, locks: version5() ? { map: locks, set: setLocks, sub: (f) => lockSubs.add(f), range: (n) => by.get(n) } : null, voices: version3() ? voiceList : null, takeVoice, userRow: version4() ? userRow : null, forgetVoices: (kind) => libs.delete(kind) }); return c; }
  if (k.hold) c.append(holdButton(k.hold, color));
  if (k.voice != null && version3()) {
    const pre = voiceSelect(k.voice, 0, color); c.append(pre);
    if (version4()) c.append(userRow(k.voice, 0, color, () => pre.refill()));
  }
  if (k.env) envelope(c);
  if (k.bars) {
    const g = el("div", "bars");
    for (const d of k.c) {
      const p = by.get(d.n), cell = el("div"), r = el("input"), s = el("span", "", d.l);
      r.type = "range"; r.min = p.lo; r.max = p.hi; r.step = 1; r.title = "Move " + d.l; r.oninput = () => put(d.n, +r.value); r.ondblclick = () => put(d.n, p.def);
      const vs = el("div", "vs"); vs.append(r); cell.append(vs, s); g.append(cell); reg(d.n, (v) => { r.value = v; });
    }
    c.append(g);
  } else for (const d of k.c) c.append(control(d, color));
  if (k.loops) { c.classList.add("wide"); c.append(loopTable(color)); }
  if (k.scope) c.append(scopeCanvas(k.scope, color));
  if (k.when) { reg(k.when.n, (v) => c.classList.toggle("off", !k.when.v.includes(v))); c.title = k.when.why; }
  if (k.only) reg("Pad tone", (v) => c.classList.toggle("off", (k.only === "voices") !== (v === 1)));
  if (k.only) c.title = k.only === "voices" ? "Used when the pad's Type is Formant" : "Used when the pad's Type is FM keys";
  return c;
}

function otherLayer() {
  const names = others(table);
  return names.length ? { id: "other", name: "Other", icon: "other", blurb: "Settings this editor has no layout for yet.", cards: [{ t: "More settings", h: "", c: names.map((n) => ({ n, l: n, f: "raw", h: "" })) }] } : null;
}

function show(id) {
  current = id;
  const all = [...LAYERS, otherLayer()].filter(Boolean), L = all.find((x) => x.id === id) || all[0];
  document.querySelectorAll("#rail button").forEach((b) => b.setAttribute("aria-current", String(b.dataset.id === L.id)));
  const m = $("#main"); m.textContent = ""; refresh.forEach((fs, i) => refresh.set(i, fs.filter((f) => f.keep)));   // the cards' own refreshers go
  const h = el("h2", "", icon(L.icon, 26) + `<span>${L.name}</span>`); h.style.setProperty("--c", `var(${COLOR[L.id]})`);
  const b = el("p", "blurb", L.blurb), g = el("div", "cards");
  m.append(h, b, g);
  // a layer is its Play card, then its Shape cards, then its Deep cards in a fold: the same three depths as the FM-1's layer button
  for (const k of L.cards) if ((k.depth ?? "shape") !== "deep") g.append(card(L, k));
  const deep = L.cards.filter((k) => k.depth === "deep");
  if (deep.length) {
    const f = el("details", "deep"), gd = el("div", "cards");
    f.append(el("summary", "", `Deep <small>${deep.map((k) => k.t).join(", ")}</small>`), gd);
    for (const k of deep) gd.append(card(L, k));
    f.style.setProperty("--c", `var(${COLOR[L.id]})`); if (qs.has("deep")) f.open = true; m.append(f);   // (?deep: open, for the screenshots)
  }
}

// ---- the mixer strip: the four layers' levels, mutes and solo
function effective() { return muteUser.map((m, i) => (m || (solo >= 0 && solo !== i) ? 1 : 0)); }
function sendMutes() { effective().forEach((m, i) => { if (val(MUTES[i][0]) !== m) put(MUTES[i][0], m); }); mixerState(); }
let mixerState = () => {};
function mixer() {
  const mx = $("#mixer"); mx.textContent = ""; const btns = [];
  MUTES.forEach(([mn, label, id], i) => {
    const s = el("div", "strip"); s.style.setProperty("--c", `var(${COLOR[id]})`);
    const nm = el("span", "nm", icon(id, 18) + label), r = el("input"), out = el("output");
    const lv = by.get(LEVELS[i]); r.type = "range"; r.min = lv.lo; r.max = lv.hi; r.oninput = () => put(LEVELS[i], +r.value);
    const m = el("button", "mute", ""), so = el("button", "solo", icon("solo", 16)); m.title = `Mute ${label} (key ${i + 1})`; so.title = `Solo ${label}`;
    m.onclick = () => { muteUser[i] ^= 1; sendMutes(); }; so.onclick = () => { solo = solo === i ? -1 : i; sendMutes(); };
    s.append(nm, r, m, so); s.append(out); mx.append(s);
    const f = (v) => { r.value = v; out.textContent = ""; }; f.keep = true;
    (refresh.get(lv.i) || refresh.set(lv.i, []).get(lv.i)).push(f); f(vals[lv.i]);
    btns.push([m, so]);
  });
  mixerState = () => btns.forEach(([m, so], i) => { const eff = effective()[i]; m.innerHTML = icon(eff ? "muted" : "speaker", 16); m.setAttribute("aria-pressed", String(!!eff)); so.setAttribute("aria-pressed", String(solo === i)); });
  mixerState();
  mx.hidden = false;
}
document.addEventListener("keydown", (e) => {
  if (!table || e.target.matches("input,select,textarea") || e.ctrlKey || e.metaKey || e.altKey) return;
  const i = "1234".indexOf(e.key); if (i >= 0) { muteUser[i] ^= 1; sendMutes(); }
});

// ---- connecting
let bundled;          // the table that came with this page (params.json): a device whose HELLO has its hash is not asked for it
const bundledTable = () => bundled ||= fetch("params.json").then((r) => (r.ok ? r.json() : null)).catch(() => null);
async function open(d) {
  if (twin && d !== dev) { twin.stop(); twin = null; }
  dev = d; status("Reading the settings from " + d.name + "…");
  try {
    table = await readTable(d, (k, n) => status(`Reading the settings… ${k}/${n}`), await bundledTable());
    vals = await readValues(d, table.params.length, table.version);
    by = new Map(table.params.map((p) => [p.name, p]));
    setBackdrop(vals[by.get("Visual")?.i] ?? 0);
    for (const p of table.params) p.fmt = "raw";
    d.table = table; d.ctlch = vals[by.get("Ctl chan")?.i] ?? 16;
    d.onEcho((i, v) => {
      setValue(i, v, false); twin?.set([[i, v]]);
      const k = MUTES.findIndex(([n]) => by.get(n).i === i);              // a layer muted on the panel (or by a lane): the mixer follows
      if (k >= 0) { muteUser[k] = v ? 1 : 0; mixerState(); }
    });
    locks.clear(); lockSubs.clear(); if (table.version >= 5) { d.onLocks = (m) => { applyLocks(m); twin?.copyLocks(locks); }; loadLocks(); }
    muteUser = MUTES.map(([n]) => (val(n) ? 1 : 0)); solo = -1; untrackedSet = untracked(); libs.clear(); clearHistory();
    const sel = $("#piece"); pieceNames = [];
    for (let k = 0; k < table.npieces; k++) { try { const r = P.parse(await d.ask(P.pieceName(k))); pieceNames.push(r && r.cmd === "name" ? r.name : ""); } catch (_) { pieceNames.push(""); } }
    sel.value = table.piece ?? 0; showPieces();                         // the piece playing on the device
    d.onPiece = (n) => { sel.value = n; showPieces(); clearHistory(); reloadValues(); if (table.version >= 5) loadLocks(); if (twin) { twin.pc(n); twin.later(); } };   // chosen on the panel: the settings are the new piece's
    L.stop(); $("#listen").hidden = d instanceof Sim || d instanceof Native; listenUi(); $("#conn").hidden = true; $("#tools").hidden = false; $("#body").hidden = false;
    rail(); mixer(); show(current); keepAwake();
    status(`${d.name}: ${table.params.length} settings.` + (table.version < 2 ? " This firmware is older than the editor: install the latest for the drum kit." : ""));
  } catch (e) { status(e.message, true); }
}
function rail() {
  const r = $("#rail"); r.textContent = "";
  for (const L of [...LAYERS, otherLayer()].filter(Boolean)) {
    const b = el("button", "", icon(L.icon, 20) + `<span>${L.name}</span>`); b.dataset.id = L.id; b.style.setProperty("--c", `var(${COLOR[L.id]})`); b.onclick = () => show(L.id); r.append(b);
  }
}

$("#connect").innerHTML = icon("plug", 18) + "Connect FM-1";
for (const [id, ic, t] of [["save", "save", "Save patch"], ["loadb", "load", "Load patch"], ["reset", "reset", "Clear patch"]]) { $("#" + id).innerHTML = icon(ic, 16) + `<span class="t">${t}</span>`; $("#" + id).title = t; }
$("#connect").onclick = async () => { try { const d = await connect(); showEmu(false); await open(d); } catch (e) { status(e.message, true); } };   // a real FM-1: no emulator beside it
$("#sim").onclick = async () => { showEmu(true); const t = await (await fetch("params.json")).json(); const d = new Sim(t); window.sim = d; await open(d); await pressOn(); startTwin({ mute: false, back: true }); };

// ---- the emulated FM-1 (emu/: the firmware itself in the browser; tools/build_pages.sh). A tile of the body on the hosted editor, the right half
// (above the cards on a narrow window). The editor never waits for it: "Try without a device" opens the table-only Sim at once and the emulator is
// its twin, with sound (twin.js). Beside a real FM-1 there is no tile and the emulator is never switched on. Without emu/ (files, the plug-in, the app, ?sim) there is no tile.
let emuAcc = null, twin = null;
const wide = () => matchMedia("(min-width: 1100px)").matches;
function foldEmu(f) { $("#emu").classList.toggle("folded", f); document.body.classList.toggle("emufold", f); $("#emux").setAttribute("aria-expanded", String(!f)); $("#emux").textContent = f ? "+" : "–"; }
$("#emux").textContent = "–"; $("#emux").onclick = () => foldEmu(!$("#emu").classList.contains("folded"));
const emuRole = (t) => { $("#emurole").textContent = t; };
function showEmu(on) {                                     // the tile is only for "Try without a device"; a real FM-1 hides it and silences it if it was on
  if (!emuAcc) return;
  document.body.classList.toggle("emu", on); $("#emu").hidden = !on;
  if (on) { if (!wide()) foldEmu(true); return; }
  twin?.stop(); twin = null;
  if (!emuLoaded) return;
  try { const d = $("#emuf").contentDocument, m = d.getElementById("mute"); if (d.getElementById("start").hidden && m.getAttribute("aria-pressed") !== "true") m.click(); } catch (_) {}
}
let emuLoaded = null;
function loadEmu() {                                        // the emulator's page loads once the tile is on screen: it sizes its controls' hit areas when it loads, and in a hidden frame (the body is hidden until a device is open) they come out 0x0 (not clickable)
  return emuLoaded ||= new Promise((res) => { const fr = $("#emuf"); fr.addEventListener("load", () => res(), { once: true }); fr.src = "emu/"; });
}
async function pressOn() {                                  // the click that starts Try also switches the emulator on (the page's user activation reaches its frame)
  try { await loadEmu(); const d = $("#emuf").contentDocument; if (emuAcc && d && !d.getElementById("start").hidden) d.getElementById("go").click(); } catch (_) {}
}
async function initEmulator() {
  if (qs.has("sim") || window.KhNative || typeof window.khSend === "function") return;
  try { if (!(await fetch("emu/index.html", { method: "HEAD" })).ok) return; } catch (_) { return; }
  try { emuAcc = (await import("./emu/parts/port_client.js")).emuAccess(); } catch (_) { return; }
  const fr = $("#emuf");
  fr.addEventListener("load", () => {                       // which emulator on the channel is this tile's: its port part announces itself ("here"); the twin follows that one
    try { const W = fr.contentWindow, P = W.BroadcastChannel.prototype, post = P.postMessage; P.postMessage = function (m, ...r) { if (m && m.t === "here") W.fm1EmuId = m.emu; return post.call(this, m, ...r); }; } catch (_) {}   // (the prototype: its channel may exist already; it says "here" every 2 s)
  });
  fr.addEventListener("load", () => {                       // its page as its panel alone (same origin: its own heading and help hidden)
    try { const st = fr.contentDocument.createElement("style"); st.textContent = "body>header,.help,.speak,.turn,footer,#reset,#reset-why{display:none!important}html{overflow:hidden}body{margin:0}main{padding:0}"; fr.contentDocument.head.append(st); } catch (_) {}
  });
  emuRole("off until Switch on");                           // its page loads when Try without a device shows the tile (loadEmu)
  setInterval(() => {
    if ($("#emu").hidden) return;                                       // its page's height, and a scale where the tile is narrower than its panel can be (560 px): the whole panel and its bar show
    try {
      const w = $("#emuw"), tw = w.clientWidth, lw = Math.max(tw, 600), sc = tw / lw, h = fr.contentDocument.body.offsetHeight + 4;
      if (tw > 0 && h > 100) { fr.style.width = lw + "px"; fr.style.height = h + "px"; fr.style.transform = sc < 1 ? `scale(${sc})` : ""; w.style.height = Math.round(h * sc) + "px"; }
    } catch (_) {}
  }, 400);
}
async function startTwin(o) {                               // the emulator copies the device the editor has open, and follows it
  if (!emuAcc || !dev) return;
  twin?.stop(); twin = new Twin(emuAcc, $("#emuf"));
  emuRole("waiting for Switch on");
  const d = dev, piece = +$("#piece").value || 0;
  await twin.start(d, table, vals, locks, piece, { ...o, done: () => emuRole("follows the editor") });
}
// the phone's Mix toggle (the strips take a third of a small screen), the screen kept awake while editing, and the installable copy
$("#mixt").innerHTML = icon("speaker", 16) + `<span class="t">Mix</span>`;
$("#mixt").onclick = () => { const o = document.body.classList.toggle("mixopen"); $("#mixt").setAttribute("aria-expanded", String(o)); };
let wake = null;
async function keepAwake() { try { if (navigator.wakeLock && document.visibilityState === "visible" && table) wake = await navigator.wakeLock.request("screen"); } catch (_) {} }
document.addEventListener("visibilitychange", keepAwake);
if ("serviceWorker" in navigator && location.protocol === "https:" && !window.KhNative) navigator.serviceWorker.register("sw.js").catch(() => {});
$("#undo").innerHTML = icon("undo", 16) + `<span class="t">Undo</span>`; $("#redo").innerHTML = icon("redo", 16) + `<span class="t">Redo</span>`; $("#undo").title = "Undo (Ctrl+Z)"; $("#redo").title = "Redo (Ctrl+Shift+Z)";
$("#undo").onclick = undo; $("#redo").onclick = redo;
document.addEventListener("keydown", (e) => {                 // Ctrl or Cmd + Z undoes; with Shift (or Y) redoes. Text fields keep their own.
  if (!table || !(e.ctrlKey || e.metaKey) || e.altKey || e.target.matches("input[type=text],input[type=number],textarea")) return;
  const k = e.key.toLowerCase();
  if (k === "z") { e.preventDefault(); (e.shiftKey ? redo : undo)(); } else if (k === "y") { e.preventDefault(); redo(); }
});
$("#reset").onclick = () => {                                 // the piece from nothing: the layers silent, the drum tracks on no machine (one undo step)
  if (!confirm("Clear this patch? The pad, lead and bass go silent and every drum track goes to Off. You can undo it.")) return;
  for (const n of ["Pad", "Lead", "Bass", "T1 machine", "T2 machine", "T3 machine", "T4 machine", "T5 machine", "T6 machine"]) setValue(by.get(n).i, 0, true);
  if (locks.size) setLocks([...locks.keys()].map((k) => [k, P.LOCK_NONE]));   // the step locks too, as the FM-1's clear does
  status("Patch cleared.");
};
$("#save").onclick = () => {   // a patch as JSON: the settings by name (so a later firmware can still read it)
  const o = { khr1: 1, settings: Object.fromEntries(table.params.filter((p) => !p.global && !p.retired).map((p) => [p.name, vals[p.i]])) };
  const name = ($("#pname").value || "patch") + ".khr1.json";
  if (window.KhNative?.save) { window.KhNative.save(name, JSON.stringify(o, null, 1)); return; }      // the Android app: the system's file picker
  const a = document.createElement("a"); a.href = URL.createObjectURL(new Blob([JSON.stringify(o, null, 1)], { type: "application/json" }));
  a.download = name; a.click();
};
$("#loadb").onclick = () => $("#load").click();
$("#load").onchange = async (e) => {
  const f = e.target.files[0]; if (!f) return;
  try { const o = JSON.parse(await f.text()); let n = 0;
    if (!o.khr1 || !o.settings) throw new Error("Not a KHR-1 patch.");
    for (const p of table.params) if (p.name in o.settings && !p.global && !p.retired) { setValue(p.i, o.settings[p.name], true); n++; }
    status(`Loaded ${n} settings from ${f.name}.`);
  } catch (err) { status(err.message, true); }
  e.target.value = "";
};
// ---- listening: the FM-1's USB audio, played here (and recorded)
const L = window.KhAudio ? new NativeListener() : new Listener(); let meterOn = false;
function meter() {
  if (!L.on) { meterOn = false; document.querySelectorAll("#meter i").forEach((i) => i.style.setProperty("--v", 0)); return; }
  L.level().forEach((v, k) => document.querySelectorAll("#meter i")[k].style.setProperty("--v", Math.min(1, v)));
  requestAnimationFrame(meter);
}
function listenUi() {
  $("#lbtn").innerHTML = icon("listen", 16) + (L.on ? "Listening" : "Listen"); $("#lbtn").setAttribute("aria-pressed", String(L.on));
  $("#rmode").value = String(table && by.has("USB audio") ? val("USB audio") : 0); $("#rmode").disabled = L.recording;
  $("#lctl").hidden = !L.on; $("#rbtn").innerHTML = icon("record", 16) + (L.recording ? "Stop and save" : "Record"); $("#rbtn").classList.toggle("rec", L.recording);
}
function inputList(list, id) {                    // the audio inputs, the chosen one selected
  const s = $("#lin"); s.textContent = ""; list.forEach((d) => { const o = new Option(d.label || "Audio input", d.deviceId); s.append(o); }); if (id) s.value = id; s.hidden = !list.length;
}
// What a recording says about itself, and its cover (a small picture drawn here: the name on the pulse's ring), so a player shows
// this and not some picture that happens to be in the same folder
async function recordingTags(name) {
  const c = document.createElement("canvas"); c.width = c.height = 300;
  const x = c.getContext("2d"), g = x.createLinearGradient(0, 0, 300, 300); g.addColorStop(0, "#251a33"); g.addColorStop(1, "#1a1226");
  x.fillStyle = g; x.fillRect(0, 0, 300, 300); x.strokeStyle = "#f08f6a"; x.lineWidth = 2;
  [40, 80, 120].forEach((r, k) => { x.globalAlpha = 1 - k * 0.28; x.beginPath(); x.arc(150, 130, r, 0, 7); x.stroke(); }); x.globalAlpha = 1;
  x.fillStyle = "#f3eefa"; x.textAlign = "center"; x.font = "600 26px sans-serif"; x.fillText(name.slice(0, 24), 150, 270);
  x.fillStyle = "#f08f6a"; x.font = "14px sans-serif"; x.fillText("KHR-1", 150, 288);
  const blob = await new Promise((res) => c.toBlob(res, "image/png"));
  return { title: name, artist: "KHR-1", date: new Date().toISOString().slice(0, 10), software: "KHR-1 editor", cover: blob ? new Uint8Array(await blob.arrayBuffer()) : null };
}
// save a file: where you choose, where the browser can ask (Chrome, Edge), else as a download
async function saveFile(blob, name) {
  if (window.showSaveFilePicker) {
    try { const h = await showSaveFilePicker({ suggestedName: name, types: [{ description: "WAV audio", accept: { "audio/wav": [".wav"] } }] }); const w = await h.createWritable(); await w.write(blob); await w.close(); return; }
    catch (e) { if (e.name === "AbortError") return; }
  }
  const a = document.createElement("a"); a.href = URL.createObjectURL(blob); a.download = name; a.click();
}
// Changing "USB audio" (the stereo mix or the stems) makes the FM-1 drop off the USB bus and come back as another device: the
// audio and MIDI ports go, and are found again here (the same settings are read afresh).
let reconnecting = false;
async function usbReenumerates() {
  if (reconnecting || dev instanceof Sim) return;
  reconnecting = true; const was = L.on; L.stop(); listenUi();
  status("The FM-1 is reconnecting over USB…");
  await new Promise((r) => setTimeout(r, 800));
  for (let k = 0; k < 25; k++) {
    try { const d = document.body.classList.contains("in-plugin") ? new Native() : await connect(); await open(d);   // (the plug-in has its own line to the FM-1: it finds the port again by itself)
      if (!d.table) throw new Error("not back yet"); reconnecting = false; if (was) await listen(); return; } catch (_) { await new Promise((r) => setTimeout(r, 1000)); }
  }
  reconnecting = false; status("The FM-1 did not come back. Press Connect FM-1.", true); $("#conn").hidden = false;
}
async function listen(want) {
  try {
    const stems = by.has("USB audio") && val("USB audio") === 1;
    status("Opening the FM-1's audio…"); const r = await L.start(want, stems ? STEM_CHANNELS : 2); L.volume(+$("#lvol").value); listenUi(); if (!meterOn) { meterOn = true; meter(); }
    inputList(r.list, r.id); localStorage.setItem("khr1.listenInput", r.label);
    status(stems && r.channels < STEM_CHANNELS ? `Listening to ${r.label}, but the browser gave ${r.channels} channels: the stems need ${STEM_CHANNELS}.` : `Listening to ${r.label}.`, stems && r.channels < STEM_CHANNELS);
    if (!want && val("Audio out") === 0 && confirm("The FM-1's speaker is on too, so you would hear it twice. Switch it to USB only (speaker off) while you listen?")) put("Audio out", 1);
  } catch (e) { L.stop(); listenUi(); if (e.list) inputList(e.list); status(e.message, true); }
}
$("#lbtn").onclick = async () => { if (L.on) { await endRecording(); L.stop(); listenUi(); } else listen(); };
$("#lin").onchange = async (e) => { if (L.on) { await endRecording(); L.stop(); } listen(e.target.value); };
$("#rmode").onchange = (e) => put("USB audio", +e.target.value);
$("#lvol").oninput = (e) => L.volume(+e.target.value);
// The drum tracks' names for the stems' files ("Kick"), "" for a track with no machine (it has no file)
const trackNames = () => [1, 2, 3, 4, 5, 6].map((t) => { const m = val(`T${t} machine`); return m ? `${t} ${MACHINES[m]}` : ""; });
// Stop recording and save it: the master as one WAV, the stems as a file each (into a folder you choose where the browser can ask)
async function endRecording() {
  if (!L.recording) return;
  const name = ($("#pname").value || "KHR-1").replace(/[\\/:*?"<>|]/g, "_");
  const meta = await recordingTags(name);
  if (by.has("USB audio") && val("USB audio") === 1) {
    const files = L.stopStems(meta, name, trackNames());
    status(files ? `Saved ${files.length} stems.` : "Nothing was recorded.");
    if (files) await saveFiles(files);
  } else {
    const b = L.stopRecording(meta);
    status(b ? "Saved the recording." : "Nothing was recorded.");
    if (b) await saveFile(b, name + ".wav");
  }
}
async function saveFiles(files) {
  if (window.showDirectoryPicker) {
    try { const dir = await showDirectoryPicker({ mode: "readwrite" }); for (const f of files) { const w = await (await dir.getFileHandle(f.name, { create: true })).createWritable(); await w.write(f.blob); await w.close(); } return; }
    catch (e) { if (e.name === "AbortError") return; }
  }
  for (const f of files) { const a = document.createElement("a"); a.href = URL.createObjectURL(f.blob); a.download = f.name; a.click(); await new Promise((r) => setTimeout(r, 200)); }
}
$("#rbtn").onclick = async () => {
  try {
    if (!L.recording) { await L.record(); status("Recording…"); }
    else await endRecording();
  } catch (e) { status(e.message, true); }
  listenUi();
};
async function reloadValues() {                                         // after the piece changes: every setting read back
  await new Promise((r) => setTimeout(r, 150));
  try { const v = await readValues(dev, table.params.length, table.version); table.params.forEach((p) => { if (!p.global) setValue(p.i, v[p.i], false); }); } catch (_) {}
}
let pieceNames = [];                                                    // the pieces' names as the device has them ("" before they are read, or on an older firmware)
function showPieces() {                                                 // the selector's entries, and the name of the piece playing in the text field
  const sel = $("#piece"), at = +sel.value || 0;
  sel.textContent = ""; for (let k = 0; k < table.npieces; k++) sel.append(new Option(`${k + 1}  ${pieceNames[k] || "Patch " + (k + 1)}`, k));
  sel.value = at; $("#pname").value = pieceNames[at] || "";
}
$("#pname").title = "The patch's name, shown on the FM-1 too. Empty: its own name.";
$("#pname").onchange = async (e) => {                                   // renaming: the device keeps it (saved with the project)
  const k = +$("#piece").value, text = e.target.value.replace(/[^\x20-\x7E]/g, "").slice(0, 11);
  try { const r = P.parse(await dev.ask(P.pieceName(k, text))); if (!r || r.cmd !== "name") throw new Error("This firmware cannot rename patches: install the latest."); pieceNames[k] = r.name; status(`Piece ${k + 1} is now ${r.name}.`); }
  catch (err) { status(err.message, true); }
  showPieces();
};
$("#piece").onchange = (e) => {
  showPieces();
  clearHistory();
  if (dev.send) dev.send([0xC0 | ((dev.ctlch || 16) - 1), +e.target.value]);
  reloadValues();
  if (table.version >= 5) setTimeout(loadLocks, 200);          // (the device's own piece change sends them too)
};
const qs = new URLSearchParams(location.search);               // ?sim&layer=pad&scroll=300: the simulated device, a layer, the scroll (screenshots, tests)
if (qs.has("sim")) {
  $("#sim").click();
  const t0 = setInterval(() => { if (!table) return; clearInterval(t0); if (qs.get("layer")) show(qs.get("layer")); if (qs.get("scroll")) $("#main").scrollTop = +qs.get("scroll"); }, 100);
} else if (window.KhNative) {                                       // inside the Android app: connected as soon as the FM-1 is plugged in and answers
  document.body.classList.add("in-app");
  let trying = false;
  const tryApp = async () => {
    if (table || trying) return; trying = true;
    try { await open(await connect()); } catch (e) { status(e.message, true); }
    trying = false; if (!table) setTimeout(tryApp, 2500);
  };
  window.ambGone = () => {                                           // unplugged: back to the connect panel, and watch for it coming back
    if (!table) return;
    L.stop(); dev?.close?.(); table = null; dev = null; $("#conn").hidden = false; $("#tools").hidden = true; $("#body").hidden = true; $("#listen").hidden = true;
    status("The FM-1 was unplugged. Plug it in again.", true); setTimeout(tryApp, 1500);
  };
  window.ambAttached = () => { if (!table) tryApp(); };
  $("#connect").onclick = () => tryApp();
  tryApp();
} else if (typeof window.khSend === "function") {                   // inside the plug-in: connected already, or as soon as the FM-1 is there
  document.body.classList.add("in-plugin");
  const tryOpen = async () => { if (table) return; await open(new Native()); if (!table) setTimeout(tryOpen, 2000); };
  tryOpen();
}
startMandala(document.querySelector(".mandala"));
initEmulator();
