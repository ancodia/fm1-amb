// SPDX-License-Identifier: MPL-2.0
// The editor's page: controls built from the device's own table, changes sent as SysEx SET, the panel's changes shown, pieces to JSON.
import * as P from "./proto.js";
import { Sim, connect, readTable, readValues } from "./device.js";

const GROUPS = ["Global", "Macro", "Pad", "Bells", "Bass", "Pulse", "Space", "Gen"];
const $ = (s) => document.querySelector(s);
let dev = null, table = null, vals = [], rows = [], pending = new Map(), timer = 0;

const status = (t, bad) => { const e = $("#status"); e.textContent = t; e.className = bad ? "bad" : ""; };

function flush() {
  timer = 0;
  const pairs = [...pending]; pending.clear();
  for (const f of P.setMany(pairs)) dev.ask(f).catch((e) => status("The device did not answer: " + e.message, true));
}
function setValue(i, v, fromUser) {
  const p = table.params[i];
  v = Math.min(Math.max(Math.round(v), p.lo), p.hi);
  vals[i] = v;
  const r = rows[i]; r.range.value = v; r.num.value = v; r.row.classList.toggle("changed", v !== p.def);
  if (fromUser) { pending.set(i, v); if (!timer) timer = setTimeout(flush, 30); }
}

function build() {
  const root = $("#params"); root.textContent = ""; rows = [];
  GROUPS.forEach((g, gi) => {
    const ps = table.params.filter((p) => p.group === gi); if (!ps.length) return;
    const sec = document.createElement("section"); sec.innerHTML = `<h2>${g}</h2>`;
    for (const p of ps) {
      const row = document.createElement("label"); row.className = "row"; row.title = (p.i < table.nrecipe ? "On the panel" : "Editor only") + (p.cc >= 0 && p.cc !== 127 ? ", CC " + p.cc : ", NRPN " + (p.i >> 7) + "/" + (p.i & 127)) + ". Double-click to reset.";
      const name = document.createElement("span"); name.textContent = p.name;
      const range = document.createElement("input"); range.type = "range"; range.min = p.lo; range.max = p.hi; range.step = 1;
      const num = document.createElement("input"); num.type = "number"; num.min = p.lo; num.max = p.hi;
      range.oninput = () => setValue(p.i, +range.value, true);
      num.onchange = () => setValue(p.i, +num.value, true);
      row.ondblclick = () => setValue(p.i, p.def, true);
      row.append(name, range, num); sec.append(row); rows[p.i] = { row, range, num };
    }
    root.append(sec);
  });
  table.params.forEach((p) => setValue(p.i, vals[p.i] ?? p.def, false));
}

async function open(d) {
  dev = d; status("Reading the settings from " + d.name + "…");
  try {
    table = await readTable(d, (k, n) => status(`Reading the settings… ${k}/${n}`));
    vals = await readValues(d); table.params.forEach((p) => { p.i = p.i ?? 0; });
    d.table = table; d.ctlch = vals[table.params.findIndex((p) => p.name === "Ctl chan")] ?? 16;
    d.onEcho((i, v) => setValue(i, v, false));
    build(); $("#tools").hidden = false; status(`${d.name}: ${table.params.length} settings.`);
  } catch (e) { status(e.message, true); }
}

$("#connect").onclick = async () => { try { await open(await connect()); } catch (e) { status(e.message, true); } };
$("#sim").onclick = async () => {
  const t = await (await fetch("params.json")).json();
  const d = new Sim(t); window.sim = d; await open(d);
};
$("#reset").onclick = () => { table.params.forEach((p) => setValue(p.i, p.def, true)); };
$("#save").onclick = () => {   // a piece as JSON: the settings by name (so a later firmware can still read it)
  const o = { amb1: 1, settings: Object.fromEntries(table.params.filter((p) => !p.global).map((p) => [p.name, vals[p.i]])) };
  const a = document.createElement("a"); a.href = URL.createObjectURL(new Blob([JSON.stringify(o, null, 1)], { type: "application/json" }));
  a.download = ($("#pname").value || "piece") + ".amb1.json"; a.click();
};
$("#load").onchange = async (e) => {
  const f = e.target.files[0]; if (!f) return;
  try { const o = JSON.parse(await f.text()); let n = 0;
    if (!o.amb1 || !o.settings) throw new Error("Not an AMB-1 piece.");
    for (const p of table.params) if (p.name in o.settings && !p.global) { setValue(p.i, o.settings[p.name], true); n++; }
    status(`Loaded ${n} settings from ${f.name}.`);
  } catch (err) { status(err.message, true); }
  e.target.value = "";
};
$("#piece").onchange = (e) => { if (dev && dev.send) dev.send([0xC0 | ((dev.ctlch || 16) - 1), +e.target.value]); setTimeout(async () => { try { vals = await readValues(dev); table.params.forEach((p) => setValue(p.i, vals[p.i], false)); } catch (_) {} }, 150); };
