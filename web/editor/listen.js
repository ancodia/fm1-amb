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

// A 16-bit stereo WAV from chunks [[left, right], ...] of Float32Array
export function wavBlob(chunks, rate) {
  const n = chunks.reduce((a, c) => a + c[0].length, 0), b = new DataView(new ArrayBuffer(44 + n * 4));
  const s = (o, t) => [...t].forEach((ch, k) => b.setUint8(o + k, ch.charCodeAt(0)));
  s(0, "RIFF"); b.setUint32(4, 36 + n * 4, true); s(8, "WAVEfmt "); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, 2, true);
  b.setUint32(24, rate, true); b.setUint32(28, rate * 4, true); b.setUint16(32, 4, true); b.setUint16(34, 16, true); s(36, "data"); b.setUint32(40, n * 4, true);
  let o = 44;
  for (const [l, r] of chunks) for (let i = 0; i < l.length; i++) for (const x of [l[i], r[i]]) {
    b.setInt16(o, Math.round(Math.max(-1, Math.min(1, x)) * 32767), true); o += 2;
  }
  return new Blob([b], { type: "audio/wav" });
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
  stopRecording() {                  // -> the WAV, or null
    if (!this.rec) return null;
    const { node, chunks } = this.rec; this.rec = null; this.src.disconnect(node); node.port.onmessage = null;
    return chunks.length ? wavBlob(chunks, this.ctx.sampleRate) : null;
  }
  stop() {
    this.stopRecording();
    this.stream?.getTracks().forEach((t) => t.stop()); this.ctx?.close();
    this.ctx = this.stream = this.gain = this.src = null; this.an = [];
  }
}
