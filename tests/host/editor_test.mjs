// SPDX-License-Identifier: MPL-2.0
// The web editor's protocol (web/editor/proto.js) against the simulated device and the firmware's own frames (tests/scenarios/remote.amb).
import fs from "fs";
import * as P from "../../web/editor/proto.js";
import { Sim, readTable, readValues } from "../../web/editor/device.js";
const table = JSON.parse(fs.readFileSync(new URL("../../web/editor/params.json", import.meta.url)));
let fails = 0;
const check = (ok, what) => { if (!ok) { console.log("FAIL", what); fails++; } };
const hex = (a) => a.map((b) => b.toString(16).padStart(2, "0")).join(" ").toUpperCase();
check(hex(P.hello()) === "F0 7D 41 01 F7", "hello frame");
check(hex(P.set([[1, 77]])) === hex([0xF0, 0x7D, 0x41, 4, 0, 1, 0, 1, 0x40, 0, 0x4D, 0xF7]).replace("40 00", "40 00"), "set frame as in remote.amb");
const N = table.params.length, h = P.parse([0xF0, 0x7D, 0x41, 1, 2, N >> 7, N & 127, 0, 0x1C, 8, 0xF7]);   // the firmware's HELLO reply (remote.amb)
check(h.cmd === "hello" && h.nparams === N && h.nrecipe === 28 && h.npieces === 8 && h.version === table.version, "firmware's hello parses: " + JSON.stringify(h));
check(table.params.length === h.nparams, "params.json is as long as the firmware's table (rebuild it: tools/gen_editor_params.sh)");
const d = new Sim(table);
const t = await readTable(d);
check(t.params.length === N && t.params.every((p, i) => p.i === i && p.name === table.params[i].name && p.lo === table.params[i].lo && p.hi === table.params[i].hi && p.def === table.params[i].def && p.group === table.params[i].group), "INFO for every setting matches the table");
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

// the drum kit
import { execFileSync } from "node:child_process";
import { existsSync } from "node:fs";
import { euclid, pattern, fromString, KITS, kitSettings, MACHINES, MACHINE_INFO, voiceSettings, NTRACKS, COMMON, TRACK_NOTE } from "../../web/editor/kit.js";
import { KIT_NAMES, KIT_FIELDS } from "../../web/editor/layout.js";
check(KIT_NAMES.length === 1 + NTRACKS * KIT_FIELDS.length && KIT_NAMES.every((n) => byName.has(n)), "every kit setting is in the firmware's table");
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
  check(!gen.custom && gen.len === 16 && gen.hits === euclid(Math.floor((vv("Hits") * 5 + 50) / 100), 16, 0) && gen.acc === 1, "the generated pattern of track 1 at the defaults");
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
  const ins = [{ kind: "audioinput", label: "Default", deviceId: "a" }, { kind: "audiooutput", label: "AMB-1 FM-1", deviceId: "o" }, { kind: "audioinput", label: "AMB-1 FM-1 Analog Stereo", deviceId: "b" }];
  check(pickInput(ins)?.deviceId === "b" && pickInput(ins.slice(0, 2)) === null, "the FM-1's audio input is picked by name, an output is not");
  const lin = [{ kind: "audioinput", label: "Built-in Microphone", deviceId: "m" }, { kind: "audioinput", label: "pid.codes Test PID Analog Stereo", deviceId: "p" }, { kind: "audioinput", label: "AMB-1 FM-1 (1209:0001)", deviceId: "q" }];
  check(pickInput(lin.slice(0, 2))?.deviceId === "p", "the FM-1 under its USB ID's name (Linux)");
  check(pickInput(lin, "AMB-1 FM-1 (1209:0001)")?.deviceId === "q" && pickInput(lin, "gone")?.deviceId === "p", "a remembered input wins, a stale one is ignored");
  check(pickInput(lin.slice(0, 1)) === null && pickInput([{ kind: "audioinput", label: "x (1209:0001)", deviceId: "default" }]) === null, "only a laptop microphone: none; the default alias is not a device");
  const w = new Uint8Array(await wavBlob([[Float32Array.of(0, 1, -1), Float32Array.of(0.5, 2, -2)]], 44100).arrayBuffer()), dv = new DataView(w.buffer);
  check(w.length === 44 + 12 && String.fromCharCode(...w.slice(0, 4)) === "RIFF" && dv.getUint32(40, true) === 12 && dv.getUint16(22, true) === 2 && dv.getUint32(24, true) === 44100, "the WAV header");
  check(dv.getInt16(44 + 4, true) === 32767 && dv.getInt16(44 + 6, true) === 32767 && dv.getInt16(44 + 10, true) === -32767 && dv.getInt16(44 + 2, true) === 16384, "the WAV samples, clipped");
  check(byName.get("Audio out")?.global && byName.get("Audio out").hi === 1, "Audio out is a global on/off setting");
  check(placed().includes("Audio out"), "Audio out is placed in the layout");
}
console.log(fails ? "EDITOR TESTS FAILED" : "editor ok"); process.exit(fails ? 1 : 0);
