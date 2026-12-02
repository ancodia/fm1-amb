// SPDX-License-Identifier: MPL-2.0
// The emulated FM-1 as the twin of the device the editor has open (emu/, the firmware in the browser): it copies the device's piece, settings
// and step locks, and follows every change after that (the editor's, and the panel's, which come back as echoes), so its screen and keys show
// what was adjusted. (The editor uses it beside the table-only Sim of "Try without a device", unmuted, and what its own panel changes goes back to the editor; a mute option remains for a quiet twin.) It is played through the emulator's port part (a BroadcastChannel on this origin): SysEx SET / LOCKSET, a program change.
import * as P from "./proto.js";
import { readValues, panelCC } from "./device.js";

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

export class Twin {
  constructor(acc, frame) { this.acc = acc; this.fr = frame; this.sent = new Map(); this.lk = new Map(); this.timer = 0; this.on = false; this.muted = false; }
  // the tile's own emulator: other emulators on this site (another tab, another editor's tile) share the channel, so the port is the one whose id the tile's frame announced
  // (editor.js notes it from its "here", every 2 s); until then there is none
  mine(m) { const id = this.fr.contentWindow && this.fr.contentWindow.fm1EmuId; return id ? [...m.values()].find((p) => p.state === "connected" && p.id.endsWith("-" + id)) : undefined; }
  port() { return this.mine(this.acc.outputs); }
  ready() { try { return !!this.fr.contentWindow.emuLast && !!this.port(); } catch (_) { return false; } }   // switched on: its first frame has come
  send(bytes) { const p = this.port(); if (p && this.ready()) try { p.send(Uint8Array.from(bytes)); } catch (_) {} }
  mute(on) {
    try { const b = this.fr.contentDocument.getElementById("mute"); if (b && (b.getAttribute("aria-pressed") === "true") !== on) b.click(); this.muted = on; } catch (_) {}
  }
  pc(n) { const c = this.table.params.find((p) => p.name === "Ctl chan"); this.send([0xC0 | ((c ? c.def : 16) - 1), n]); }

  // dev: the device the editor has open (a Midi, or the Sim); table, vals (the editor's), locks (its Map), piece. Waits, without holding anything up,
  // for the emulator to be switched on. opts: mute (a real FM-1's twin is silent), back (the emulator's own panel changes go to the editor: the Sim's), done()
  async start(dev, table, vals, locks, piece, opts = {}) {
    this.dev = dev; this.table = table; this.on = true;
    while (this.on && !this.ready()) await sleep(300);
    if (!this.on) return;
    this.mute(!!opts.mute);
    if (opts.back) this.listen();
    this.pc(piece ?? 0); await sleep(250);               // the piece's own settings first, then the device's over them
    this.copy(vals); this.copyLocks(locks);
    const ask = dev.ask.bind(dev), send = dev.send.bind(dev);
    this.ask0 = dev.ask; this.send0 = dev.send;
    dev.ask = (f, ms) => { this.mirror(f); return ask(f, ms).then((r) => { this.after(f); return r; }); };   // what the editor sends goes to the twin too
    dev.send = (b) => { send(b); if ((b[0] & 0xF0) === 0xC0) { this.pc(b[1]); this.later(); } };               // the piece chosen in the editor
    if (opts.done) opts.done();
  }
  listen() {                                             // the emulator's panel: a CC (or NRPN) is a setting turned, an unasked LOCKS a step lock held
    const inp = this.mine(this.acc.inputs); if (!inp) return;
    const c = this.table.params.find((p) => p.name === "Ctl chan"), st = { table: this.table, ctlch: c ? c.def : 16, nrpn: {} };
    this.rx = (e) => {
      const m = [...e.data], d = this.dev;
      const r = panelCC(st, m);
      if (r) { this.sent.set(r[0], r[1]); if (d.setOne) d.setOne(r[0], r[1]); d.echo(r[0], r[1]); return; }
      if (m[0] === 0xF0 && m[3] === 0x0F) { const l = P.parse(m); if (l && l.cmd === "locks") { this.lk = new Map(l.locks); d.locks = new Map(l.locks); if (d.onLocks) d.onLocks(m); } }
    };
    this.inp = inp; inp.addEventListener("midimessage", this.rx);
  }
  stop() {
    this.on = false; clearTimeout(this.timer);
    if (this.inp && this.rx) this.inp.removeEventListener("midimessage", this.rx);
    if (this.dev && this.ask0) { this.dev.ask = this.ask0; this.dev.send = this.send0; }
    if (this.muted) this.mute(false);
  }
  settable(p) { return !p.global && !p.retired; }   // (the computer's own: Ctl chan, USB audio, Autoplay ... stay the emulator's)
  copy(vals) {
    const pairs = this.table.params.filter((p) => this.settable(p) && this.sent.get(p.i) !== vals[p.i]).map((p) => [p.i, vals[p.i]]);
    for (const [i, v] of pairs) this.sent.set(i, v);
    for (const f of P.setMany(pairs)) this.send(f);      // (many at once: the emulator's screen says nothing)
  }
  copyLocks(locks) {
    const pairs = [];
    for (const [k, v] of locks) if (this.lk.get(k) !== v) pairs.push([k, v]);
    for (const k of this.lk.keys()) if (!locks.has(k)) pairs.push([k, P.LOCK_NONE]);
    this.lk = new Map(locks);
    for (let k = 0; k < pairs.length; k += P.LOCK_SET_MAX) this.send(P.lockSet(pairs.slice(k, k + P.LOCK_SET_MAX)));
  }
  set(pairs) {                                           // a setting the panel changed (an echo): one pair says its name on the twin's screen too
    const p = pairs.filter(([i]) => this.settable(this.table.params[i]));
    for (const [i, v] of p) this.sent.set(i, v);
    if (p.length) for (const f of P.setMany(p)) this.send(f);
  }
  mirror(f) {                                            // a frame the editor sends the device: the settings and the locks go to the twin as they are
    if (f[3] === 0x04) {
      const b = f.slice(4, -1), n = (b[0] << 7) | b[1];
      for (let k = 0; k < n; k++) { const o = 2 + 5 * k; this.sent.set((b[o] << 7) | b[o + 1], ((b[o + 2] << 14) | (b[o + 3] << 7) | b[o + 4]) - (1 << 20)); }
      this.send(f);
    }
    else if (f[3] === 0x10) this.send(f);
  }
  after(f) { if ([0x06, 0x08, 0x10].includes(f[3])) this.later(); }   // new patterns, a voice from the library, locks: what changed may be more than was said
  later() { clearTimeout(this.timer); this.timer = setTimeout(() => this.resync(), 400); }
  async resync() {                                       // read the device again and send the twin what differs
    if (!this.on) return;
    try {
      const vals = await readValues(this.dev, this.table.params.length, this.table.version);
      this.copy(vals);
      if (this.table.version >= 5) { const r = P.parse(await this.dev.ask(P.locks())); if (r && r.cmd === "locks") this.copyLocks(new Map(r.locks)); }
    } catch (_) {}
  }
}
