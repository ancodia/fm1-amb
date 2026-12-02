// SPDX-License-Identifier: MPL-2.0
// The web editor's protocol (web/editor/proto.js) against the simulated device and the firmware's own frames (tests/scenarios/remote.amb).
import fs from "fs";
import * as P from "../../web/editor/proto.js";
import { Sim, readTable, readValues } from "../../web/editor/device.js";
import { osc, osc1 } from "../../web/editor/wave.js";
const table = JSON.parse(fs.readFileSync(new URL("../../web/editor/params.json", import.meta.url)));
let fails = 0;
const check = (ok, what) => { if (!ok) { console.log("FAIL", what); fails++; } };
const hex = (a) => a.map((b) => b.toString(16).padStart(2, "0")).join(" ").toUpperCase();
check(hex(P.hello()) === "F0 7D 41 01 F7", "hello frame");
check(hex(P.set([[1, 77]])) === hex([0xF0, 0x7D, 0x41, 4, 0, 1, 0, 1, 0x40, 0, 0x4D, 0xF7]).replace("40 00", "40 00"), "set frame as in remote.amb");
const N = table.params.length, h = P.parse([0xF0, 0x7D, 0x41, 1, table.version, N >> 7, N & 127, 0, 0x1C, 8, 0xF7]);   // the firmware's HELLO reply (remote.amb)
check(h.cmd === "hello" && h.nparams === N && h.nrecipe === 28 && h.npieces === 8 && h.version === table.version, "firmware's hello parses: " + JSON.stringify(h));
check(table.params.length === h.nparams, "params.json is as long as the firmware's table (rebuild it: tools/gen_editor_params.sh)");
const d = new Sim(table);
const t = await readTable(d);
check(t.params.length === N && t.params.every((p, i) => p.i === i && p.name === table.params[i].name && p.lo === table.params[i].lo && p.hi === table.params[i].hi && p.def === table.params[i].def && p.group === table.params[i].group), "INFO for every setting matches the table");
// the table is not read setting by setting when HELLO's hash is one the editor has (params.json, or one read before)
{
  const counted = (tb) => { const x = new Sim(tb); x.infos = 0; const ask = x.ask.bind(x); x.ask = (f) => { if (f[3] === 2) x.infos++; return ask(f); }; return x; };
  check(Number.isInteger(table.hash) && table.hash > 0, "params.json has the table's hash (tools/gen_editor_params.sh)");
  const hh = P.parse(await new Sim(table).ask(P.hello()));
  check(hh.hash === table.hash, "HELLO carries the hash: " + hh.hash);
  check(P.parse([0xF0, 0x7D, 0x41, 1, 5, 2, 0x5C, 0, 0x1C, 8, 0, 0xF7]).hash === null, "an older firmware's HELLO has no hash");
  let x = counted(table), r = await readTable(x, () => {}, table);
  check(x.infos === 0 && r.from === "bundled" && r.params.length === N && r.params.every((p, i) => p.i === i && p.name === table.params[i].name && p.cc === (table.params[i].cc === 127 ? -1 : table.params[i].cc) && p.global === !!table.params[i].global && p.hi === table.params[i].hi), "the bundled table is used when the hash matches: " + x.infos + " INFO asks");
  r.params[0].fmt = "raw"; check(!("fmt" in table.params[0]), "the bundled table is not changed by the editor");
  const store = new Map(); globalThis.localStorage = { get length() { return store.size; }, key: (i) => [...store.keys()][i] ?? null, getItem: (k) => store.get(k) ?? null, setItem: (k, v) => store.set(k, String(v)), removeItem: (k) => store.delete(k) };
  const other = { ...table, hash: table.hash ^ 1 };
  x = counted(other); r = await readTable(x, () => {}, table);
  check(x.infos === N && r.from === "device", "a different hash: every setting is read (" + x.infos + ")");
  check([...store.keys()].join() === "kharayo.table." + other.hash, "... and kept: " + [...store.keys()]);
  x = counted(other); r = await readTable(x, () => {}, table);
  check(x.infos === 0 && r.from === "cache" && r.params.length === N && r.params[5].name === table.params[5].name, "the next open uses what was kept: " + x.infos + " INFO asks");
  delete globalThis.localStorage;
  const none = { ...table }; delete none.hash; x = counted(none); r = await readTable(x, () => {}, table);
  check(x.infos === N && r.from === "device", "no hash (older firmware): every setting is read");
}
const v0 = await readValues(d, table.params.length);
check(v0.every((v, i) => v === table.params[i].def), "GET gives the defaults");
const r = P.parse(await d.ask(P.set([[1, 77], [30, 700], [2, 99999], [500, 1]])));
check(r.cmd === "set" && r.taken === 3, "SET takes 3 of 4 (one has no such setting)");
const v1 = await readValues(d, table.params.length);
check(v1[1] === 77 && v1[30] === 700 && v1[2] === table.params[2].hi, "SET applied, clamped to the range");
check(P.parse(await d.ask([0xF0, 0x7D, 0x41, 0x55, 0xF7])).code === 1, "unknown command is error 1");
check(P.parse(await d.ask(P.info(500))).code === 3, "no such setting is error 3");
check(P.setMany(Array.from({ length: 130 }, (_, i) => [i, 0])).length === 3, "130 settings go in 3 frames");
const p0 = table.params[0];
check(P.ccValue(p0, p0.hi) === 127 && P.ccValue(p0, p0.lo) === 0, "CC spans the range");
check(hex(P.nrpn(16, 130, { lo: 0, hi: 16383 }, 300).flat()) === "BF 63 01 BF 62 02 BF 06 02 BF 26 2C", "NRPN frame: index 130, value 300");
check(hex(P.nrpn(16, 259, { lo: 0, hi: 16383 }, 5).flat()) === "BF 63 02 BF 62 03 BF 06 00 BF 26 05", "NRPN frame: index 259 is in the third bank");
check(hex(P.trig(2, 90)) === "F0 7D 41 05 02 5A F7", "TRIG frame");
check(P.parse(await d.ask(P.trig(2, 90))).track === 2 && P.parse(await d.ask(P.trig(9, 90))).code === 3, "the Sim answers TRIG, and refuses a track that is not there");
check(P.parse(await d.ask(P.getRange(250, 128))).values.length === N - 250 && P.parse(await d.ask(P.getRange(250, 128))).first === 250, "GET of a range stops at the last setting");
let echoed = null; d.onEcho((i, v) => (echoed = [i, v])); d.panel(5, 12);
check(echoed && echoed[0] === 5 && echoed[1] === 12, "the panel's change is echoed");
// the layout: every setting of the firmware's table is placed once, and every formatter gives text at both ends and the default
import { LAYERS, LOOPS, FMT, CHOICE, placed, others } from "../../web/editor/layout.js";
check(others(table).length === 0, "the layout leaves out: " + others(table).join(", "));
const pl = placed();
check(pl.filter((n, i) => pl.indexOf(n) !== i).length === 0, "a setting is placed twice: " + pl.filter((n, i) => pl.indexOf(n) !== i).join(", "));
const byName = new Map(table.params.map((p) => [p.name, p]));
check(pl.every((n) => byName.has(n)), "the layout names a setting the firmware lacks: " + pl.filter((n) => !byName.has(n)).join(", "));
const ctls = [];
for (const L of LAYERS) for (const k of L.cards) {
  for (const c of k.c) ctls.push([c.n, c.f]);
  if (k.loops) for (const [t, , f] of LOOPS) for (let i = 1; i <= 4; i++) ctls.push([t.replace("{n}", i), f]);
}
for (const [n, f] of ctls) {
  const p = byName.get(n);
  check(typeof FMT[f] === "function", `${n}: no formatter ${f}`);
  if (!p || typeof FMT[f] !== "function") continue;
  const lo = p.lo === -1 ? 0 : p.lo;
  for (const v of [lo, p.def === -1 ? 0 : p.def, p.hi]) { const t = FMT[f](v); check(typeof t === "string" && t.length && !/NaN|undefined/.test(t), `${n} (${f}) at ${v}: "${t}"`); }
  if (CHOICE[f]) check(CHOICE[f].length === p.hi - p.lo + 1, `${n}: ${CHOICE[f].length} choices for ${p.lo}..${p.hi}`);
}
check(table.params.filter((p) => /^Mute /.test(p.name)).every((p) => p.global), "the mutes are the player's, not a piece's");
check(table.params.filter((p) => /^T\d mute$/.test(p.name)).length === 6 && table.params.filter((p) => /^T\d mute$/.test(p.name)).every((p) => p.global), "the drum tracks' mutes are the player's too");

// the drum kit
import { execFileSync } from "node:child_process";
import { existsSync } from "node:fs";
import { euclid, pattern, fromString, KITS, kitSettings, MACHINES, MACHINE_INFO, voiceSettings, NTRACKS, COMMON, TRACK_NOTE } from "../../web/editor/kit.js";
import { KIT_NAMES, KIT_FIELDS, KIT_FX } from "../../web/editor/layout.js";
check(KIT_NAMES.length === 8 + NTRACKS * (KIT_FIELDS.length + KIT_FX.length) && KIT_NAMES.every((n) => byName.has(n)), "every kit setting is in the firmware's table");
check(table.params.filter((p) => p.retired).length === 9, "nine settings are retired (the thump's and hats' own)");
if (existsSync("app/build/tests/amb_test")) {
  const want = +execFileSync("app/build/tests/amb_test", ["--euclid"]).toString().trim();
  let h = 2166136261;
  for (let k = 0; k <= 16; k++) for (let n = 1; n <= 16; n++) for (let r = 0; r < 16; r++) h = Math.imul(h ^ euclid(k, n, r), 16777619) >>> 0;
  check(h === want, `the editor's rings are the firmware's (${h} against ${want})`);
}
check(euclid(3, 8, 0) === fromString("x..x..x.").hits && euclid(4, 16, 0) === fromString("x...x...x...x...").hits, "a ring is as the firmware draws it");
{
  const dv = new Sim(table); const vv = (n) => dv.v[byName.get(n).i];
  const gen = pattern(vv, 1);                                    // the defaults: Hits 35 of the thump's 5, 16 steps
  check(!gen.custom && gen.len === 16 && gen.hits === euclid(Math.floor((vv("Hits") * 5 + 50) / 100), 16, 0) && gen.acc === (gen.hits & -gen.hits), "the generated pattern of track 1 at the defaults");
  const cus = pattern(vv, 1, true);
  check(cus.custom && cus.hits === (0x11 | (0x11 << 8)) && cus.acc === 1, "the drawn pattern of track 1 at the defaults: the thump on 1, 5, 9, 13");
  check(pattern(vv, 3).len === 7 && pattern(vv, 2).len === 12, "the hats' lengths");
}
for (const k of KITS) {
  check(k.tracks.length === NTRACKS, `${k.name}: six tracks`);
  const names = new Set();
  for (const [n, v] of kitSettings(k, true)) {
    const p = byName.get(n); names.add(n);
    check(!!p, `${k.name}: no setting ${n}`);
    if (p) check(Number.isInteger(v) && v >= p.lo && v <= p.hi, `${k.name}: ${n} = ${v} is outside ${p.lo}..${p.hi}`);
  }
  check(kitSettings(k, false).every(([n]) => !/hits|acc|steps|gen/.test(n)), `${k.name}: sounds only means no patterns`);
  k.tracks.forEach((tr, i) => { if (tr.pattern) check(tr.pattern.length <= 16 && (tr.steps ?? tr.pattern.length) <= 16 && tr.pattern.length <= (tr.steps ?? 16), `${k.name} track ${i + 1}: the pattern is longer than its steps`); });
}
for (let m = 1; m < MACHINES.length; m++) {
  check(voiceSettings(1, m).every(([n, v]) => { const p = byName.get(n); return p && v >= p.lo && v <= p.hi; }), `${MACHINES[m]}: its voice is in range`);
  for (const [f, , fmt] of [...MACHINE_INFO[m].c, ...COMMON]) {
    const p = byName.get(`T1 ${f}`); check(!!p && typeof FMT[fmt] === "function", `${MACHINES[m]}: ${f}`);
    if (p) for (const v of [p.lo === -1 ? 0 : p.lo, p.hi]) { const t = FMT[fmt](v); check(typeof t === "string" && t.length && !/NaN|undefined/.test(t), `${MACHINES[m]} ${f} (${fmt}) at ${v}: "${t}"`); }
  }
}
check(kitSettings(KITS[0], true).filter(([n]) => /T[123] (machine|pitch|follow|decay|sweep|sweep t|colour|shape|tone|level|pan|reverb|echo|chokes|note)$/.test(n)).every(([n, v]) => v === byName.get(n).def), "the first kit is the firmware's defaults (its sounds)");
check(TRACK_NOTE.every((v, i) => v === byName.get(`T${i + 1} note`).def), "the tracks' usual notes are the defaults");
{ // USB audio: the FM-1 is picked by name; a recording is a valid 16-bit stereo WAV; the Audio out setting is placed
  const { pickInput, wavBlob } = await import("../../web/editor/listen.js");
  const ins = [{ kind: "audioinput", label: "Default", deviceId: "a" }, { kind: "audiooutput", label: "KHARAYO FM-1", deviceId: "o" }, { kind: "audioinput", label: "KHARAYO FM-1 Analog Stereo", deviceId: "b" }];
  check(pickInput(ins)?.deviceId === "b" && pickInput(ins.slice(0, 2)) === null, "the FM-1's audio input is picked by name, an output is not");
  const lin = [{ kind: "audioinput", label: "Built-in Microphone", deviceId: "m" }, { kind: "audioinput", label: "pid.codes Test PID Analog Stereo", deviceId: "p" }, { kind: "audioinput", label: "KHARAYO FM-1 (1209:0001)", deviceId: "q" }];
  check(pickInput(lin.slice(0, 2))?.deviceId === "p", "the FM-1 under its USB ID's name (Linux)");
  check(pickInput(lin, "KHARAYO FM-1 (1209:0001)")?.deviceId === "q" && pickInput(lin, "gone")?.deviceId === "p", "a remembered input wins, a stale one is ignored");
  check(pickInput(lin.slice(0, 1)) === null && pickInput([{ kind: "audioinput", label: "x (1209:0001)", deviceId: "default" }]) === null, "only a laptop microphone: none; the default alias is not a device");
  const w = new Uint8Array(await wavBlob([[Float32Array.of(0, 1, -1), Float32Array.of(0.5, 2, -2)]], 44100).arrayBuffer()), dv = new DataView(w.buffer);
  check(w.length === 44 + 12 && String.fromCharCode(...w.slice(0, 4)) === "RIFF" && dv.getUint32(40, true) === 12 && dv.getUint16(22, true) === 2 && dv.getUint32(24, true) === 44100, "the WAV header");
  check(dv.getInt16(44 + 4, true) === 32767 && dv.getInt16(44 + 6, true) === 32767 && dv.getInt16(44 + 10, true) === -32767 && dv.getInt16(44 + 2, true) === 16384, "the WAV samples, clipped");
  {   // a tagged recording: still a valid WAV (the audio first), with title and cover in tags after it
    const cover = Uint8Array.of(0x89, 0x50, 0x4e, 0x47, 1, 2, 3);
    const t = new Uint8Array(await wavBlob([[Float32Array.of(0, 1, -1), Float32Array.of(0.5, 2, -2)]], 44100, { title: "PATCH5", artist: "KHARAYO", date: "2026-11-30", cover }).arrayBuffer()), tv = new DataView(t.buffer);
    const ids = []; for (let o = 12; o + 8 <= t.length;) { const n = tv.getUint32(o + 4, true); ids.push(String.fromCharCode(...t.slice(o, o + 4))); o += 8 + n + (n & 1); }
    check(tv.getUint32(4, true) === t.length - 8 && ids.join() === "fmt ,data,LIST,id3 ", "a tagged WAV: its RIFF size and chunk order (" + ids.join() + ")");
    const txt = new TextDecoder("latin1").decode(t);
    check(txt.includes("INAM") && txt.includes("PATCH5") && txt.includes("TIT2") && txt.includes("APIC") && txt.includes("image/png") && txt.includes("ID3"), "a tagged WAV: title, ID3 and the cover");
    check(dv.getUint32(40, true) === 12 && tv.getUint32(40, true) === 12, "tags leave the audio as it was");
  }
  {   // stems: 11 channels, a file each; a channel picked into a mono or stereo WAV; fewer channels than 11: refused
    const { stemFiles, STEMS, STEM_CHANNELS } = await import("../../web/editor/listen.js");
    const chunk = Array.from({ length: 11 }, (_, c) => Float32Array.of(c / 20, -c / 20, 0.5));
    const mono = new Uint8Array(await wavBlob([chunk], 44100, null, [4]).arrayBuffer()), mv = new DataView(mono.buffer);
    check(mv.getUint16(22, true) === 1 && mv.getUint32(40, true) === 6 && mv.getInt16(44, true) === Math.round(0.2 * 32767), "a mono WAV of one channel");
    const st = new Uint8Array(await wavBlob([chunk], 44100, null, [2, 3]).arrayBuffer()), sv = new DataView(st.buffer);
    check(sv.getUint16(22, true) === 2 && sv.getInt16(44, true) === Math.round(0.1 * 32767) && sv.getInt16(46, true) === Math.round(0.15 * 32767), "a stereo WAV of channels 3 and 4 (the bells)");
    const files = stemFiles([chunk], 44100, { title: "PATCH5", artist: "KHARAYO" }, "PATCH5", ["1 Kick", "", "3 Metal", "", "", ""]);
    check(STEM_CHANNELS === 11 && STEMS.length === 9 && files.map((f) => f.name).join("|") === "PATCH5 - Pad.wav|PATCH5 - Lead.wav|PATCH5 - Bass.wav|PATCH5 - T1 1 Kick.wav|PATCH5 - T3 3 Metal.wav",
      "the stems' files: pad, lead, bass and the tracks that have a machine (" + files.map((f) => f.name).join("|") + ")");
    const drum = new Uint8Array(await files[3].blob.arrayBuffer());
    check(new DataView(drum.buffer).getUint16(22, true) === 1 && new TextDecoder("latin1").decode(drum).includes("PATCH5 - T1 1 Kick"), "a drum stem is mono and tagged with its own title");
    let refused = ""; try { stemFiles([[Float32Array.of(0), Float32Array.of(0)]], 44100, null, "x"); } catch (e) { refused = e.message; }
    check(/gave 2 audio channels; the stems need 11/.test(refused), "a browser that gives only two channels: refused, not saved wrong (" + refused + ")");
  }
  check(byName.get("USB audio")?.global && byName.get("USB audio").hi === 1 && placed().includes("USB audio"), "USB audio (stereo or stems) is a global on/off setting, placed in the layout");
  check(byName.get("Audio out")?.global && byName.get("Audio out").hi === 1, "Audio out is a global on/off setting");
  check(placed().includes("Audio out"), "Audio out is placed in the layout");
}
{ // the voice library, the new patterns and undo (library.js and history.js against the firmware and the Sim)
  const { generate, library, KINDS } = await import("../../web/editor/library.js");
  const { History } = await import("../../web/editor/history.js");
  const { isCustom } = await import("../../web/editor/kit.js");
  if (existsSync("app/build/tests/amb_test")) {          // the new patterns are the firmware's (same seeds, same machines)
    const want = execFileSync("app/build/tests/amb_test", ["--gen"]).toString().trim().split("\n");
    const M = [[1, 2, 3, 4, 5, 6], [3, 0, 3, 1, 5, 2]], got = [];
    for (let seed = 0; seed < 50; seed++) for (const m of M) got.push(generate(m, seed).map((r) => (r ? `${r.steps},${r.hits},${r.turn};` : "-;")).join(""));
    const bad = got.findIndex((g, i) => g !== want[i]);
    check(got.length === want.length && bad < 0, `the editor draws the firmware's new patterns (differs at line ${bad}: ${got[bad]} against ${want[bad]})`);
  }
  const lib = KINDS.map((_, k) => library(table, k));
  check(lib.every((l, k) => l.length > 0 && l.every((e) => e.name.length > 0 && e.name.length <= 23)), "every kind has voices, named in 23 characters");
  check(lib[3].slice(0, 6).map((e) => e.name).join() === "Kick,Snare,Metal,FM,Tone,Noise", "the drums' library starts with the six machines");
  check(new Set(lib[0].map((e) => e.name)).size === lib[0].length, "the pad's voices are one a piece");
  check(lib[3].every((e) => !/\d\.\d/.test(e.name)) && lib[3].some((e) => / - /.test(e.name)) && new Set(lib[3].map((e) => e.name)).size === lib[3].length, "the drum voices are named in words, and each name is its own");
  const dv = new Sim(table), at = (n) => byName.get(n).i, ask = async (f) => P.parse(await dv.ask(f));
  const vn = await ask(P.voices(0, 0));
  check(vn.cmd === "voices" && vn.kind === 0 && vn.total === lib[0].length && vn.names.join() === lib[0].map((e) => e.name).join(), "VOICES answers the names");
  check((await ask(P.voices(3, 20))).start === 20 && (await ask(P.voices(9, 0))).code === 3, "VOICES pages, and a kind that is not there is error 3");
  const level = dv.v[at("Pad")];
  const vr = await ask(P.voice(0, 2, 0));
  check(vr.cmd === "voice" && dv.v[at("Pad tone")] === table.pieces[2].v[at("Pad tone")] && dv.v[at("Pad")] === level, "VOICE copies a pad voice and keeps the level");
  check((await ask(P.voice(0, 99, 0))).code === 3, "VOICE of an entry that is not there is error 3");
  dv.v[at("T4 machine")] = 0; dv.v[at("T4 gen hits")] = 0;
  await ask(P.voice(3, 0, 3));                                   // the stock kick into track 4 (off)
  check(dv.v[at("T4 machine")] === 1 && dv.v[at("T4 pitch")] === 36 && dv.v[at("T4 gen hits")] > 0, "a drum voice turns a track on, and it has hits");
  check(dv.v[at("T4 level")] === table.params[at("T4 level")].def, "a drum voice leaves the track's level");
  dv.v[at("T5 machine")] = 3; dv.v[at("Hits")] = 0;
  const before = dv.v.slice();
  check((await ask(P.regen())).cmd === "regen" && dv.v[at("Drum seed")] !== before[at("Drum seed")] && dv.v[at("Hits")] > 0 && dv.v[at("Drum mode")] === 0, "REGEN moves the seed and brings Hits up from 0");
  check([1, 2, 3, 4, 5].every((t) => dv.v[at(`T${t} steps`)] >= 1) && dv.v[at("T6 steps")] === before[at("T6 steps")], "REGEN leaves an off track alone");
  const vv = (n) => dv.v[at(n)];
  check(isCustom((n) => ({ "Drum mode": 0, Hits: 0 })[n]) && !isCustom((n) => ({ "Drum mode": 0, Hits: 5 })[n]) && isCustom((n) => ({ "Drum mode": 1, Hits: 50 })[n]), "Hits 0 is custom, as is Drum mode Custom");
  void vv;
  // undo: steps, grouping, redo, a command's step
  const h = new History(), cur = { 1: 5, 2: 7 }, now = (i) => cur[i];
  h.note(1, 5, 0); cur[1] = 6; h.note(1, 6, 100); cur[1] = 7; h.note(2, 7, 200); cur[2] = 8;      // one drag: two settings, one step
  h.note(1, 7, 5000); cur[1] = 9;                                                                    // later: another step
  check(h.canUndo && !h.canRedo, "history has steps");
  let w = h.undo(now); Object.assign(cur, Object.fromEntries(w));
  check(w.size === 1 && cur[1] === 7, "undo takes the last step");
  w = h.undo(now); Object.assign(cur, Object.fromEntries(w));
  check(w.size === 2 && cur[1] === 5 && cur[2] === 7, "a drag is one step, back to where it began");
  check(h.undo(now) === null && h.canRedo, "nothing more to undo; redo is there");
  w = h.redo(now); Object.assign(cur, Object.fromEntries(w));
  check(cur[1] === 7 && cur[2] === 8, "redo puts the drag back");
  h.note(1, 7, 9000); check(!h.canRedo, "a new change drops the redo steps");
  h.push(new Map([[3, 1]])); h.note(4, 0, 9010);
  check(h.undo(now).size === 1 && h.undo(now).has(3), "a command is a step of its own, not grouped");
}
{ // a piece's name
  const dv = new Sim(table), ask = async (f) => P.parse(await dv.ask(f));
  check((await ask(P.pieceName(0))).name === "PATCH1", "NAME asks for a piece's name");
  check((await ask(P.pieceName(0, "My one"))).name === "My one" && (await ask(P.pieceName(0))).name === "My one", "NAME sets it");
  check((await ask(P.pieceName(0, ""))).name === "PATCH1", "an empty name is the piece's own");
  check((await ask(P.pieceName(9))).code === 3 && (await ask(P.pieceName(1, "ABCDEFGHIJKL"))).code === 2, "a piece that is not there, a name that is too long: errors");
}
{ // the player's own sounds: saved, listed first in the library, applied, renamed, deleted; a drum's go on any track
  const dv = new Sim(table), at = (n) => byName.get(n).i, ask = async (f) => P.parse(await dv.ask(f));
  dv.setOne(at("Bass wave"), 2); dv.setOne(at("Bass cut"), 35);
  const saved = await ask(P.usave(2, 0, null, "Growl"));
  check(saved.cmd === "usave" && saved.kind === 2 && saved.id === 0, "USAVE makes a new sound with the first id");
  check(JSON.stringify((await ask(P.usounds(2))).sounds) === JSON.stringify([{ id: 0, machine: 0, name: "Growl" }]), "USOUNDS lists it");
  check((await ask(P.voices(2, 0))).names[0] === "Growl", "VOICES has it first");
  dv.setOne(at("Bass wave"), 0); dv.setOne(at("Bass cut"), 100);
  await ask(P.voice(2, 0, 0));
  check(dv.v[at("Bass wave")] === 2 && dv.v[at("Bass cut")] === 35, "VOICE entry 0 brings the saved sound back, the new settings too");
  check((await ask(P.uname(2, 0, "Howl"))).cmd === "uname" && (await ask(P.usounds(2))).sounds[0].name === "Howl", "UNAME renames it");
  check((await ask(P.usave(2, 0, 5, "x"))).code === 3 && (await ask(P.usave(0, 0, null, "bad\x07"))).code === 3 && (await ask(P.usave(0, 0, null, "ABCDEFGHIJKL"))).code === 2, "a sound that is not there, a bad name, a long one: errors");
  dv.setOne(at("T3 filter"), 40); dv.setOne(at("T3 crush"), 25);
  const th = await ask(P.usave(3, 2, null, "Thud"));
  await ask(P.voice(3, 0, 4));
  check(th.id === 0 && dv.v[at("T5 filter")] === 40 && dv.v[at("T5 crush")] === 25, "a drum's sound, saved from track 3, goes onto track 5 (tone and crush too)");
  for (let k = 0; k < 32; k++) await ask(P.usave(0, 0, null, "p" + k));
  check((await ask(P.usave(0, 0, null, "one more"))).code === 4, "a kind holds 32: the 33rd is error 4");
  check((await ask(P.udel(2, 0))).cmd === "udel" && (await ask(P.usounds(2))).sounds.length === 0 && (await ask(P.udel(2, 0))).code === 3, "UDEL takes it out, and once only");
}
{ // step locks (firmware protocol 5): the frames as remote.amb has them, the Sim's answers, and the key of a step
  const dv = new Sim(table), ask = async (f) => P.parse(await dv.ask(f));
  check(hex(P.locks()) === "F0 7D 41 0F F7", "LOCKS frame");
  check(hex(P.lockSet([[P.lockKey(0, 4, P.LF.pitch), 47]])) === "F0 7D 41 10 00 01 01 01 40 00 2F F7", "LOCKSET frame as in remote.amb");
  check(hex(P.lockSet([[129, P.LOCK_NONE]])) === "F0 7D 41 10 00 01 01 01 3E 00 00 F7", "a lock taken away is -32768 (3E 00 00)");
  let r = await ask(P.lockSet([[129, 47], [P.lockKey(1, 7, P.LF.velocity), 20], [P.lockKey(2, 0, P.LF.chance), 50]]));
  check(r.cmd === "locks" && r.locks.length === 3 && r.locks[0][0] === 129 && r.locks[0][1] === 47, "LOCKSET is answered with the locks (sorted by key)");
  check((await ask(P.locks())).locks.length === 3, "LOCKS gives them again");
  r = await ask(P.lockSet([[129, 200], [P.lockKey(7, 0, 1), 40], [P.lockKey(0, 0, P.LF.velocity), 0], [P.lockKey(0, 1, 11), 1]]));
  check(r.locks.length === 3, "a pitch of 200, a track that is not there, a level of 0 and a field that is not there are refused");
  r = await ask(P.lockSet([[129, P.LOCK_NONE]]));
  check(r.locks.length === 2 && !r.locks.some(([k]) => k === 129), "LOCK_NONE takes one away");
  const { lockStep } = await import("../../web/editor/kit.js");
  const vv = (n) => ({ "Drum mode": 0, "Hits": 100, "T1 steps": 16, "T1 gen hits": 4, "T1 gen turn": 0 })[n];
  check(lockStep(vv, 1, 5, false) === 5, "a lock sits on the step");
  check([0, 1, 4, 8, 12].map((s) => lockStep(vv, 1, s, true)).join() === "0,-1,1,2,3", "Lock follow: the hits of a ring of 4 in 16 are numbered 0..3, a rest has none");
  const turned = (n) => (n === "T1 gen turn" ? 2 : vv(n));
  check([2, 6, 10, 14].map((s) => lockStep(turned, 1, s, true)).join() === "0,1,2,3" && lockStep(turned, 1, 4, true) === -1, "Lock follow: a turn of 2 moves the hits, and their numbers go with them");
}
// the bass oscillators' waves as the editor draws them (wave.js, the firmware's bass_osc without the band-limiting)
const near = (a, b) => Math.abs(a - b) < 1e-9;
check(near(osc(0.25, 0), 1) && near(osc(0.75, 0), -1), "sine");
check(near(osc(0.25, 100), 0) && near(osc(0.5, 100), 1), "triangle");
check(near(osc(0.5, 200), 0) && near(osc(0.25, 200), -0.5), "saw");
check(near(osc(0.25, 300), -0.7) && near(osc(0.75, 300), 0.7), "square, 0.7");
check(near(osc(0.3, 50), osc(0.3, 0, 50) * 0.5 + osc(0.3, 100, 50) * 0.5), "a blend halfway between sine and triangle");
check(near(osc(0.3, 300, 50), osc(0.3, 300)) && osc(0.3, 300, 10) !== osc(0.3, 300, 50), "warp 50 is none, and warp moves a square");
check(near(osc(0.05, 300, 10), -0.7) && Math.abs(osc(0.5, 300, 10) - 0.1140) < 1e-3, "a narrow pulse: a short deep part (14 % of the turn), then a long shallow one, zero mean");
check(near(osc(0.25, 0, 50), 1) && osc(0.25, 0, 20) !== 1, "a warped sine moves its peak");
check(near(osc1(0, 0, 50, 0, 0, 0), 0) && near(osc1(0, 0, 50, 0, 1, 0), 1), "osc 1: the sub starts at its peak");
check(FMT.warp(50) === "None" && FMT.wshape(150) === "Triangle → Saw 50%" && FMT.wshape(300) === "Square" && FMT.detune(7) === "±3.5 cents", "wave formats");
{ // the layers: Song, Pad, Lead, Bass, Drums, FX, Setup (the FM-1's layer buttons), each Play, then Shape, then Deep
  const ids = LAYERS.map((L) => L.id).join();
  check(ids === "song,pad,lead,bass,drums,fx,setup", "the layers are in the order of the FM-1's buttons: " + ids);
  let ok = true;
  for (const L of LAYERS) {
    const d = L.cards.map((k) => k.depth ?? "?");
    const play = L.cards.filter((k) => k.depth === "play");
    if (d.some((x) => !["play", "shape", "deep"].includes(x))) { ok = false; console.log("  card without a depth in", L.id); }
    if (d[0] !== "play" || play.length !== 1) { ok = false; console.log("  " + L.id + ": one Play card, first"); }
    if (d.join().replace(/shape,/g, "s,").indexOf("deep") >= 0 && d.lastIndexOf("shape") > d.indexOf("deep")) { ok = false; console.log("  " + L.id + ": Deep after Shape"); }
    if (play[0] && play[0].c.length !== (L.id === "setup" ? 2 : 4)) { ok = false; console.log("  " + L.id + ": the Play card's settings"); }
  }
  check(ok, "each layer: a Play card first (four settings), then Shape cards, then Deep cards");
}
console.log(fails ? "EDITOR TESTS FAILED" : "editor ok"); process.exit(fails ? 1 : 0);
