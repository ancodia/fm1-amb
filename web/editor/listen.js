// SPDX-License-Identifier: MPL-2.0
// Listen to the FM-1 over its USB audio (it is a USB audio input, "KHARAYO FM-1") and record what it plays.
// The browser takes the sound from the FM-1's audio device; nothing here talks to the firmware, except that Listen
// offers to switch the FM-1 to "USB only" (its speaker off) so the sound is not heard twice.

// The FM-1's USB audio is named by its USB ID on some systems (Linux: "pid.codes Test PID", the shared test ID 1209:0001)
const NAME = /kharayo|fm-?1|1209:0001|pid\.codes/i;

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

// A 16-bit WAV from chunks [[ch0, ch1, ...], ...] of Float32Array: the channels `ch` of them (default 0 and 1, a stereo file; [4], a
// mono one); meta ({title, artist, date, software, cover}): tags after the audio
export function wavBlob(chunks, rate, meta, ch = [0, 1]) {
  const nch = ch.length, bytes = nch * 2, n = chunks.reduce((a, c) => a + c[ch[0]].length, 0), b = new DataView(new ArrayBuffer(44 + n * bytes));
  const tags = meta ? wavTags(meta) : new Uint8Array(0);
  const s = (o, t) => [...t].forEach((c, k) => b.setUint8(o + k, c.charCodeAt(0)));
  s(0, "RIFF"); b.setUint32(4, 36 + n * bytes + tags.length, true); s(8, "WAVEfmt "); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, nch, true);
  b.setUint32(24, rate, true); b.setUint32(28, rate * bytes, true); b.setUint16(32, bytes, true); b.setUint16(34, 16, true); s(36, "data"); b.setUint32(40, n * bytes, true);
  let o = 44;
  for (const c of chunks) for (let i = 0; i < c[ch[0]].length; i++) for (const k of ch) {
    b.setInt16(o, Math.round(Math.max(-1, Math.min(1, c[k][i])) * 32767), true); o += 2;
  }
  return new Blob([b, tags], { type: "audio/wav" });
}

// The stems (the FM-1's USB audio setting "USB audio" = Stems): 11 channels, each part dry on its own. A file each: the pad and the
// bells in stereo, the bass and the six drum tracks in mono.
export const STEM_CHANNELS = 11;
export const STEMS = [["Pad", [0, 1]], ["Bells", [2, 3]], ["Bass", [4]], ...[1, 2, 3, 4, 5, 6].map((t) => [`T${t}`, [4 + t]])];
// -> [{ name: "<base> - Pad.wav", blob }, ...]; tracks: six names ("Kick", or "" for a track with no machine: no file)
export function stemFiles(chunks, rate, meta, base, tracks = []) {
  const got = chunks.length ? chunks[0].length : 0;
  if (got < STEM_CHANNELS) throw new Error(`The browser gave ${got} audio channel${got === 1 ? "" : "s"}; the stems need ${STEM_CHANNELS}. Try Chrome or Edge, or take the stems in your DAW.`);
  const out = [];
  STEMS.forEach(([label, ch], k) => {
    const t = k - 3, what = t >= 0 ? (tracks[t] ? `${label} ${tracks[t]}` : null) : label;
    if (!what) return;
    out.push({ name: `${base} - ${what}.wav`, blob: wavBlob(chunks, rate, meta && { ...meta, title: `${meta.title} - ${what}` }, ch) });
  });
  return out;
}

const WORKLET = `class Grab extends AudioWorkletProcessor {
  process(inp) { const c = inp[0]; if (c && c[0]) this.port.postMessage(c.length > 1 ? c.map((x) => x.slice()) : [c[0].slice(), c[0].slice()]); return true; }
}
registerProcessor("grab", Grab);`;

export class Listener {
  constructor() { this.ctx = null; this.stream = null; this.rec = null; this.gain = null; this.an = []; this.vol = 0.8; }
  get on() { return !!this.ctx; }
  get recording() { return !!this.rec; }
  async start(want, channels = 2) {   // want: a device's id, else the FM-1 is picked; channels: 2, or 11 for the stems; -> { id, label, list, channels }
    if (!navigator.mediaDevices?.getUserMedia) throw new Error("This browser cannot take audio in (use Chrome or Edge on localhost or https).");
    const probe = await navigator.mediaDevices.getUserMedia({ audio: true });      // the permission, so the devices have names
    probe.getTracks().forEach((t) => t.stop());
    const all = await navigator.mediaDevices.enumerateDevices(), list = inputs(all);
    const dev = want ? list.find((d) => d.deviceId === want) : pickInput(all, localStorage.getItem("kharayo.listenInput"));
    if (!dev) { const e = new Error(list.length ? "Pick the FM-1 in the list (on Linux it may be called “pid.codes Test PID”)." : "No audio input found. Plug the FM-1 in over USB."); e.list = list; throw e; }
    const raw = { deviceId: { exact: dev.deviceId }, echoCancellation: false, noiseSuppression: false, autoGainControl: false };
    // more than two channels: ask for exactly that many first (a browser may treat "ideal" as a hint and give a stereo pair), then for what it will give
    try { this.stream = await navigator.mediaDevices.getUserMedia({ audio: { ...raw, channelCount: channels > 2 ? { exact: channels } : { ideal: 2 } } }); }
    catch (e) { if (channels <= 2) throw e; this.stream = await navigator.mediaDevices.getUserMedia({ audio: { ...raw, channelCount: { ideal: channels } } }); }
    const ctx = this.ctx = new AudioContext({ latencyHint: "interactive" });     // the device's own rate (Firefox refuses another)
    const src = ctx.createMediaStreamSource(this.stream), split = ctx.createChannelSplitter(2);
    this.gain = ctx.createGain(); this.gain.gain.value = this.vol;
    src.connect(this.gain).connect(ctx.destination);
    src.connect(split);
    this.an = [0, 1].map((k) => { const a = ctx.createAnalyser(); a.fftSize = 1024; split.connect(a, k); return a; });
    this.src = src; this.label = dev.label;
    this.channels = this.stream.getAudioTracks()[0]?.getSettings?.().channelCount || src.channelCount || 2;   // what the browser gave
    return { id: dev.deviceId, label: dev.label, list, channels: this.channels };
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
    const node = new AudioWorkletNode(this.ctx, "grab", { numberOfOutputs: 0, channelCountMode: "max" }), chunks = [];
    node.port.onmessage = (e) => chunks.push(e.data);
    this.src.connect(node); this.rec = { node, chunks };
  }
  stopRecording(meta) {              // -> the WAV (tagged with meta, see wavBlob), or null
    if (!this.rec) return null;
    const { node, chunks } = this.rec; this.rec = null; this.src.disconnect(node); node.port.onmessage = null;
    return chunks.length ? wavBlob(chunks, this.ctx.sampleRate, meta) : null;
  }
  stopStems(meta, base, tracks) {    // -> the stems' files [{ name, blob }] (stemFiles), or null; throws when fewer channels came
    if (!this.rec) return null;
    const { node, chunks } = this.rec; this.rec = null; this.src.disconnect(node); node.port.onmessage = null;
    return chunks.length ? stemFiles(chunks, this.ctx.sampleRate, meta, base, tracks) : null;
  }
  stop() {
    this.stopRecording();
    this.stream?.getTracks().forEach((t) => t.stop()); this.ctx?.close();
    this.ctx = this.stream = this.gain = this.src = null; this.an = [];
  }
}

// Inside the Android app: the app takes the FM-1's USB audio itself (a browser's microphone permission and input choice are no use there)
// and plays it on the phone. Same shape as Listener; recording is not in the app yet.
export class NativeListener {
  constructor() { this.vol = 0.8; this.isOn = false; this.rec = null; }
  get on() { return this.isOn; }
  get recording() { return false; }
  async start() {
    const r = await new Promise((res) => { window.khAudioStarted = res; window.KhAudio.start(); });
    if (!r.ok) throw new Error(r.error);
    this.isOn = true; this.volume(this.vol); this.channels = 2;
    return { id: "usb", label: r.label, list: [], channels: 2 };
  }
  volume(v) { this.vol = v; if (this.isOn) window.KhAudio.volume(v); }
  level() { try { return JSON.parse(window.KhAudio.level()); } catch (_) { return [0, 0]; } }
  async record() { throw new Error("Recording is not in the app yet."); }
  stopRecording() { return null; }
  stopStems() { return null; }
  stop() { if (this.isOn) window.KhAudio.stop(); this.isOn = false; }
}
