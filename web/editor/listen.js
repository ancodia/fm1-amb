// SPDX-License-Identifier: MPL-2.0
// Listen to the FM-1 over its USB audio (it is a USB audio input, "AMB-1 FM-1") and record what it plays.
// The browser takes the sound from the FM-1's audio device; nothing here talks to the firmware, except that Listen
// offers to switch the FM-1 to "USB only" (its speaker off) so the sound is not heard twice.

// The FM-1's USB audio is named by its USB ID on some systems (Linux: "pid.codes Test PID", the shared test ID 1209:0001)
const NAME = /amb-?1|fm-?1|1209:0001|pid\.codes/i;

// The audio inputs (labels need the microphone permission), and the one that is the FM-1: the one chosen before
// (`remembered`, a label), else the first whose label matches, else null
export const inputs = (devices) => devices.filter((d) => d.kind === "audioinput" && d.deviceId !== "default" && d.deviceId !== "communications");
export function pickInput(devices, remembered) {
  const l = inputs(devices);
  return (remembered && l.find((d) => d.label === remembered)) || l.find((d) => NAME.test(d.label)) || null;
}

// Tags for a WAV, so a player shows what it is (and its own cover) instead of guessing, say a picture from the same folder:
// a RIFF LIST/INFO chunk (title, artist, date, software) and an "id3 " chunk (ID3v2.3: title, artist, year and the cover, a PNG).
const latin1 = (t) => Uint8Array.from([...String(t)].map((ch) => (ch.charCodeAt(0) < 256 ? ch.charCodeAt(0) : 63)));
const u32be = (n) => [n >>> 24, (n >>> 16) & 255, (n >>> 8) & 255, n & 255];
const cat = (...a) => { const o = new Uint8Array(a.reduce((n, x) => n + x.length, 0)); let k = 0; for (const x of a) { o.set(x, k); k += x.length; } return o; };
function riffChunk(id, body) {                                     // id: 4 characters; padded to an even length
  const pad = body.length & 1;
  return cat(latin1(id), Uint8Array.of(body.length & 255, (body.length >>> 8) & 255, (body.length >>> 16) & 255, body.length >>> 24), body, new Uint8Array(pad));
}
export function wavTags(meta) {                                    // -> the bytes to follow the data chunk
  const z = (t) => cat(latin1(t), Uint8Array.of(0));
  const info = [["INAM", meta.title], ["IART", meta.artist], ["ICRD", meta.date], ["ISFT", meta.software]].filter(([, v]) => v).map(([id, v]) => riffChunk(id, z(v)));
  const out = [];
  if (info.length) out.push(riffChunk("LIST", cat(latin1("INFO"), ...info)));
  const frame = (id, body) => cat(latin1(id), Uint8Array.from(u32be(body.length)), Uint8Array.of(0, 0), body);
  const text = (id, v) => frame(id, cat(Uint8Array.of(0), latin1(v)));
  const frames = [meta.title && text("TIT2", meta.title), meta.artist && text("TPE1", meta.artist), meta.date && text("TYER", String(meta.date).slice(0, 4)),
    meta.cover && frame("APIC", cat(Uint8Array.of(0), z("image/png"), Uint8Array.of(3), Uint8Array.of(0), meta.cover))].filter(Boolean);
  if (frames.length) {
    const body = cat(...frames), n = body.length;
    out.push(riffChunk("id3 ", cat(latin1("ID3"), Uint8Array.of(3, 0, 0, (n >>> 21) & 127, (n >>> 14) & 127, (n >>> 7) & 127, n & 127), body)));   // the size is 4 x 7 bits
  }
  return cat(...out);
}

// A 16-bit stereo WAV from chunks [[left, right], ...] of Float32Array; meta ({title, artist, date, software, cover}): tags after the audio
export function wavBlob(chunks, rate, meta) {
  const n = chunks.reduce((a, c) => a + c[0].length, 0), b = new DataView(new ArrayBuffer(44 + n * 4));
  const tags = meta ? wavTags(meta) : new Uint8Array(0);
  const s = (o, t) => [...t].forEach((ch, k) => b.setUint8(o + k, ch.charCodeAt(0)));
  s(0, "RIFF"); b.setUint32(4, 36 + n * 4 + tags.length, true); s(8, "WAVEfmt "); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, 2, true);
  b.setUint32(24, rate, true); b.setUint32(28, rate * 4, true); b.setUint16(32, 4, true); b.setUint16(34, 16, true); s(36, "data"); b.setUint32(40, n * 4, true);
  let o = 44;
  for (const [l, r] of chunks) for (let i = 0; i < l.length; i++) for (const x of [l[i], r[i]]) {
    b.setInt16(o, Math.round(Math.max(-1, Math.min(1, x)) * 32767), true); o += 2;
  }
  return new Blob([b, tags], { type: "audio/wav" });
}

const WORKLET = `class Grab extends AudioWorkletProcessor {
  process(inp) { const c = inp[0]; if (c && c[0]) this.port.postMessage([c[0].slice(), (c[1] || c[0]).slice()]); return true; }
}
registerProcessor("grab", Grab);`;

export class Listener {
  constructor() { this.ctx = null; this.stream = null; this.rec = null; this.gain = null; this.an = []; this.vol = 0.8; }
  get on() { return !!this.ctx; }
  get recording() { return !!this.rec; }
  async start(want) {           // want: a device's id, else the FM-1 is picked; -> { id, label, list }
    if (!navigator.mediaDevices?.getUserMedia) throw new Error("This browser cannot take audio in (use Chrome or Edge on localhost or https).");
    const probe = await navigator.mediaDevices.getUserMedia({ audio: true });      // the permission, so the devices have names
    probe.getTracks().forEach((t) => t.stop());
    const all = await navigator.mediaDevices.enumerateDevices(), list = inputs(all);
    const dev = want ? list.find((d) => d.deviceId === want) : pickInput(all, localStorage.getItem("amb1.listenInput"));
    if (!dev) { const e = new Error(list.length ? "Pick the FM-1 in the list (on Linux it may be called “pid.codes Test PID”)." : "No audio input found. Plug the FM-1 in over USB."); e.list = list; throw e; }
    this.stream = await navigator.mediaDevices.getUserMedia({ audio: { deviceId: { exact: dev.deviceId }, channelCount: 2, echoCancellation: false, noiseSuppression: false, autoGainControl: false } });
    const ctx = this.ctx = new AudioContext({ latencyHint: "interactive" });     // the device's own rate (Firefox refuses another)
    const src = ctx.createMediaStreamSource(this.stream), split = ctx.createChannelSplitter(2);
    this.gain = ctx.createGain(); this.gain.gain.value = this.vol;
    src.connect(this.gain).connect(ctx.destination);
    src.connect(split);
    this.an = [0, 1].map((k) => { const a = ctx.createAnalyser(); a.fftSize = 1024; split.connect(a, k); return a; });
    this.src = src; this.label = dev.label;
    return { id: dev.deviceId, label: dev.label, list };
  }
  volume(v) { this.vol = v; if (this.gain) this.gain.gain.value = v; }
  level() {                          // peak of each channel, 0..1
    return this.an.map((a) => { const d = new Float32Array(a.fftSize); a.getFloatTimeDomainData(d); let m = 0; for (const x of d) m = Math.max(m, Math.abs(x)); return m; });
  }
  async record() {
    if (!this.ctx || this.rec) return;
    if (!this.ctx.audioWorklet) throw new Error("This browser cannot record the stream.");
    const url = URL.createObjectURL(new Blob([WORKLET], { type: "text/javascript" }));
    await this.ctx.audioWorklet.addModule(url); URL.revokeObjectURL(url);
    const node = new AudioWorkletNode(this.ctx, "grab", { numberOfOutputs: 0 }), chunks = [];
    node.port.onmessage = (e) => chunks.push(e.data);
    this.src.connect(node); this.rec = { node, chunks };
  }
  stopRecording(meta) {              // -> the WAV (tagged with meta, see wavBlob), or null
    if (!this.rec) return null;
    const { node, chunks } = this.rec; this.rec = null; this.src.disconnect(node); node.port.onmessage = null;
    return chunks.length ? wavBlob(chunks, this.ctx.sampleRate, meta) : null;
  }
  stop() {
    this.stopRecording();
    this.stream?.getTracks().forEach((t) => t.stop()); this.ctx?.close();
    this.ctx = this.stream = this.gain = this.src = null; this.an = [];
  }
}
