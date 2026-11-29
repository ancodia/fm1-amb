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
const h = P.parse([0xF0, 0x7D, 0x41, 1, 2, 1, 1, 0, 0x1C, 8, 0xF7]);   // the firmware's HELLO reply in remote.amb
check(h.cmd === "hello" && h.nparams === 129 && h.nrecipe === 28 && h.npieces === 8, "firmware's hello parses: " + JSON.stringify(h));
check(table.params.length === h.nparams, "params.json is as long as the firmware's table (rebuild it: tools/gen_editor_params.sh)");
const d = new Sim(table);
const t = await readTable(d);
check(t.params.length === 129 && t.params.every((p, i) => p.i === i && p.name === table.params[i].name && p.lo === table.params[i].lo && p.hi === table.params[i].hi && p.def === table.params[i].def && p.group === table.params[i].group), "INFO for every setting matches the table");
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
console.log(fails ? "EDITOR TESTS FAILED" : "editor ok"); process.exit(fails ? 1 : 0);
