// SPDX-License-Identifier: MPL-2.0
// The device's menu pages made from the editor's cards (web/editor/layout.js) and the settings' table (web/editor/params.json):
// app/menu.gen.h. Every card that is not already a page of the panel becomes a page of four knobs (a card of more than four settings
// is two or more pages), under its layer's page, so everything the editor can set can be set on the device too. The cards are the
// sound's own groups (Envelope, Choir, E-piano, Strike, Loops ...). The sound editor to come will write its own groups the same way.
// usage: node tools/gen_menu.mjs [--check]   (--check: fail if app/menu.gen.h is not what the cards give)
import { readFileSync, writeFileSync } from "node:fs";
import { LAYERS, LOOPS } from "../web/editor/layout.js";
const root = new URL("..", import.meta.url).pathname;
const t = JSON.parse(readFileSync(root + "web/editor/params.json", "utf8"));
const idx = new Map(t.params.map((p) => [p.name, p.i]));
const TOP = { song: "V_GARDEN", pad: "V_PAD", bells: "V_BELLS", bass: "V_BASS", pulse: "V_PULSE", space: "V_SPACE", glitch: "V_SPACE", device: "V_SETUP" };   // the glitch layer is a page of FX
// what the panel's own pages (ui.c's VIEW_KNOB) already have, by the editor's name for it: a setting is on one page only (the
// scenario menu_audit.amb checks it, with the list of every setting the cards have that this makes: MENU_NEED)
const COVERED = new Set(["Tempo", "Density", "Evolve", "Drift",
  "Pad", "Pad tone", "Bright", "Swell", "Pad rise", "Pad fall", "Pad cut",
  "Bells", "Bell tone", "Bell oct", "Bell ring", "Bell idx", "Bell fade", "Bell idx+",
  "Bass", "Bass oct", "Glide", "Fifth", "Bass sine", "Bass sub", "Bass rel",
  "Pulse", "Hits", "Drum vary", "Swing",
  "Echo", "Reverb", "Size", "Drive",
  "Tune", "Ctl chan"]);
// a setting that sits with the settings of another card, and the names of pages (a card, or several that were merged)
const MOVE = { "Clock in": "Tuning & MIDI" };
const NAME = { "Key & Tempo": "Key & Scale", "Decay + Humanize": "Humanize", "Oscillators": "Shape + Send", "Tuning & MIDI": "MIDI", "Stutter": "Glitch", "Piece change": "Entry", "Stutter on": "Glitch 2", "Filter & Width": "Width & Range", "Groove": "Groove & locks", "Start-up & screen": "Audio & start" };
const SHORT = { "Swell cycle": "Arc time", "Brightness": "Bright", "Formant 1 Q": "Form1 Q", "Formant 2 Q": "Form2 Q", "Formant 2 mix": "Form2 mix", "Index ← Bright": "Idx<Brt",
  "Index ← Swell": "Idx<Swl", "2nd harmonic": "2nd harm", "High note": "High", "Low note": "Low", "Strike index": "Strike", "Index decay": "Idx decay", "Index decay +": "Idx dec+",
  "Decay tilt": "Tilt", "Octave chance": "Oct %", "To reverb": "To verb", "Bandwidth": "Bandw", "Modulation": "Modul", "Control ch": "Ctl ch", "Velocity step": "Step", "Build-up": "Build", "Vowel from": "From", "Vowel to": "To", "Strike noise": "Noise", "Op 3 ratio": "Ratio", "Op 3 level": "Level" };
const lab = (l) => SHORT[l] ?? l;
const q = (s) => JSON.stringify(s);
const pages = [];                                   // {top, name, cont, rows: [[index, label]]}
const need = [];                                    // every setting the cards have that is not the kit's (the audit's list)
for (const L of LAYERS) {
  for (const k of L.cards) if (!k.loops && !k.kit) for (const x of k.c || []) need.push(idx.get(x.n));
  for (const k of L.cards) if (k.loops) for (const [pat] of LOOPS) for (let n = 1; n <= 4; n++) need.push(idx.get(pat.replace("{n}", n)));
}
const moved = new Map();                            // card title -> rows moved into it
for (const L of LAYERS) for (const k of L.cards) for (const x of k.c || []) if (MOVE[x.n]) { moved.set(MOVE[x.n], [...(moved.get(MOVE[x.n]) || []), [idx.get(x.n), lab(x.l)]]); }
for (const L of LAYERS) {
  const cards = [];
  for (const k of L.cards) {
    if (k.loops) { for (const [pat, l] of LOOPS) cards.push({ t: "Loop " + l.toLowerCase().replace("fm index", "index").replace("ratio shift", "ratio"), rows: [1, 2, 3, 4].map((n) => [idx.get(pat.replace("{n}", n)), "Loop " + n]) }); continue; }
    if (k.kit) continue;                              // the kit has its own pages (Kit, Drum, and the drum's sound)
    const rows = (k.c || []).filter((x) => !COVERED.has(x.n) && !MOVE[x.n]).map((x) => [idx.get(x.n), lab(x.l)]).concat(moved.get(k.t) || []);
    if (rows.length) cards.push({ t: k.t, rows, cont: !!k.cont });
  }
  for (let c = 0; c < cards.length; c++) {          // two small cards that follow each other share a page
    let { t: name, rows } = cards[c];
    if (rows.length <= 2)                           // small cards that follow each other share a page (up to four settings)
      while (c + 1 < cards.length && cards[c + 1].rows.length <= 2 && rows.length + cards[c + 1].rows.length <= 4 && !cards[c + 1].t.startsWith("Loop")) {
        const both = name + " + " + cards[c + 1].t; if (both.length <= 16) name = both;
        rows = rows.concat(cards[++c].rows);
      }
    name = NAME[name] ?? name;
    const np = Math.ceil(rows.length / 4);          // a card of more than four is split evenly (5: 3 and 2), never a page of one
    for (let a = 0, p = 0; p < np; p++) {
      const n = Math.floor(rows.length / np) + (p < rows.length % np ? 1 : 0);
      pages.push({ top: TOP[L.id], name: name + (p ? " " + (p + 1) : ""), cont: p || cards[c].cont ? 1 : 0, rows: rows.slice(a, a + n) });
      a += n;
    }
  }
}
let h = "/* generated by tools/gen_menu.mjs from web/editor/layout.js and params.json: do not edit */\n";
h += `#ifndef MENU_GEN_H\n#define MENU_GEN_H\n#define MENU_NGEN ${pages.length}\n#endif\n`;
h += "#ifdef MENU_WANT_TABLE\n/* each page: its parent page, whether it goes on from the one before (a card of more than four settings), its name, the four settings (K_NONE: none) and what each is called */\n";
h += "static const struct { uint8_t parent, cont; const char *name; uint16_t knob[4]; const char *label[4]; } MENU_GEN[MENU_NGEN] = {\n";
for (const p of pages) {
  const r = [...p.rows]; while (r.length < 4) r.push(["K_NONE", ""]);
  h += `    {${p.top}, ${p.cont}, ${q(p.name)}, {${r.map((x) => x[0]).join(", ")}}, {${r.map((x) => q(x[1])).join(", ")}}},\n`;
}
h += "};\n#endif\n";
h += `#ifdef MENU_WANT_AUDIT\n/* every setting of the editor's cards but the kit's: each is on one page (the audit counts them) */\nstatic const uint16_t MENU_NEED[] = {${[...new Set(need)].join(", ")}};\n#endif\n`;
const out = root + "app/menu.gen.h";
if (process.argv.includes("--check")) {
  let cur = ""; try { cur = readFileSync(out, "utf8"); } catch (_) {}
  if (cur !== h) { console.error("app/menu.gen.h is out of date: run node tools/gen_menu.mjs"); process.exit(1); }
} else { writeFileSync(out, h); console.log(`app/menu.gen.h: ${pages.length} pages`); }
