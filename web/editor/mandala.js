// SPDX-License-Identifier: MPL-2.0
// The mandala behind the editor: a port of the dregan.dev site's mandala-bar.js (its music page: a full-window background whose centre
// wanders). The FM-1's screen draws the same thing (app/ui.c, "the backdrop"). 42 rings, each 0.86 of the one outside and turned a little
// more; the inner ones are sharp hexagons, the outer ones petals that breathe; the colour drifts across a green-free arc.
// setBackdrop(0 moving | 1 still | 2 off) is the Backdrop setting (Setup); a hidden window or reduced motion stops the clock.

const LAYERS = 42, SIDES = 6, SCALE = 0.86, OUTER = 2, FRAME_MS = 50;
const SHARP = Math.cos(Math.PI / SIDES), PETAL_MAX = 1.45;
const MORPH_PULSE = 0.35, MORPH_SWAY = 0.15, MORPH_SPEED = 1.2;
const HUE_START = 185, HUE_ARC = 240, HUE_RING = 0.20, HUE_SPEED = 0.15;

let canvas, ctx, W = 0, H = 0, t = 20, last = 0, mode = 0, raf = 0;
const reduce = typeof matchMedia === "function" && matchMedia("(prefers-reduced-motion: reduce)").matches;

function resize() {
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  W = window.innerWidth; H = window.innerHeight;
  canvas.width = W * dpr; canvas.height = H * dpr;
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  draw();
}

// One ring: inner rings (frac 0) are sharp hexagons; outer rings are rounded petals that morph and breathe.
function trace(cx, cy, r, rot, cf, frac, ring) {
  const step = (Math.PI * 2) / SIDES, cut = frac * 0.1;
  ctx.moveTo(cx + r * Math.cos(rot + cut * 0.5 * step), cy + r * Math.sin(rot + cut * 0.5 * step));
  for (let v = 0; v < SIDES; v++) {
    const phase = t * MORPH_SPEED + ring * 0.5 + v * 1.7;
    const rcv = r * cf * (1 + frac * MORPH_PULSE * Math.sin(phase));
    const mid = rot + (v + 0.5) * step + frac * MORPH_SWAY * Math.sin(phase * 0.8 + 1);
    const next = rot + (v + 1) * step;
    ctx.quadraticCurveTo(cx + rcv * Math.cos(mid), cy + rcv * Math.sin(mid),
      cx + r * Math.cos(next - cut * 0.5 * step), cy + r * Math.sin(next - cut * 0.5 * step));
    ctx.quadraticCurveTo(cx + r * Math.cos(next), cy + r * Math.sin(next),
      cx + r * Math.cos(next + cut * 0.5 * step), cy + r * Math.sin(next + cut * 0.5 * step));
  }
  ctx.closePath();
}

function draw() {
  if (!ctx) return;
  ctx.clearRect(0, 0, W, H);
  if (mode === 2) return;
  const cx = W * 0.5 + W * 0.20 * Math.sin(t * 0.13), cy = H * 0.5 + H * 0.20 * Math.cos(t * 0.09);
  const twist = 0.15 + 0.1 * Math.sin(t * 0.2);
  const rings = [];
  let r = Math.max(W, H) * OUTER * 0.6;
  for (let i = 0; i < LAYERS; i++) {
    const u = (1 - Math.cos(i * HUE_RING + t * HUE_SPEED)) / 2, frac = 1 - i / (LAYERS - 1);
    rings.push({ r, rot: i * twist + t * 0.05, hue: (HUE_START + u * HUE_ARC) % 360, fade: frac, frac: frac ** 2, cf: SHARP + frac ** 2 * (PETAL_MAX - SHARP) });
    r *= SCALE;
  }
  for (let i = 0; i < LAYERS - 1; i++) {
    const a = rings[i], b = rings[i + 1];
    ctx.beginPath(); trace(cx, cy, a.r, a.rot, a.cf, a.frac, i); trace(cx, cy, b.r, b.rot, b.cf, b.frac, i + 1);
    ctx.fillStyle = `hsla(${a.hue},85%,55%,${0.22 * (1 - a.fade * 0.85)})`; ctx.fill("evenodd");
  }
  ctx.lineWidth = 1;
  for (let i = 0; i < LAYERS; i++) {
    const a = rings[i];
    ctx.beginPath(); trace(cx, cy, a.r, a.rot, a.cf, a.frac, i);
    ctx.strokeStyle = `hsla(${a.hue},90%,60%,${1 - a.fade * 0.85})`; ctx.stroke();
  }
}

function loop(ts) {
  raf = 0;
  if (mode !== 0 || document.hidden || reduce) return;
  if (ts - last >= FRAME_MS) { t += (ts - last) / 1000; last = ts; draw(); }
  raf = requestAnimationFrame(loop);
}

export function setBackdrop(m) {
  mode = m;
  if (canvas) canvas.hidden = m === 2;
  draw();
  if (m === 0 && !raf && !reduce) { last = performance.now(); raf = requestAnimationFrame(loop); }
}

export function startMandala(el) {
  canvas = el; ctx = canvas.getContext("2d");
  window.addEventListener("resize", resize);
  document.addEventListener("visibilitychange", () => { if (!document.hidden) setBackdrop(mode); });
  resize(); setBackdrop(0);
}
