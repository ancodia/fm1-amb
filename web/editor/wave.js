// SPDX-License-Identifier: MPL-2.0
// The bass oscillators' waves as the firmware makes them (app/dsp/amb.c bass_comp, bass_osc), without the band-limiting: what the editor draws.
// Four waves in a row (shape 0 sine, 100 triangle, 200 saw, 300 square), a blend between neighbours; warp 0..100 (50: none) is a square's
// pulse width (5..95 %) and, on the others, a skew of the turn (phase distortion).

const TAU = Math.PI * 2;
export const WAVE_NAMES = ["Sine", "Triangle", "Saw", "Square"];

const saw = (t) => 2 * t - 1;
function comp(k, t, warp) {
  if (k === 3) {
    const d = warp === 50 ? 0.5 : 0.05 + 0.009 * warp;
    return (saw(t) - saw(t < d ? t + (1 - d) : t - d)) * (0.5 / Math.max(d, 1 - d)) * 0.7;
  }
  let e = t;
  if (warp !== 50) { const w = 0.05 + 0.009 * warp; e = t < w ? (0.5 * t) / w : 0.5 + (0.5 * (t - w)) / (1 - w); }
  return k === 0 ? Math.sin(TAU * e) : k === 1 ? (e < 0.5 ? 4 * e - 1 : 3 - 4 * e) : saw(e);
}

// the wave at phase t (turns; any value), for a shape and a warp
export function osc(t, shape, warp = 50) {
  t -= Math.floor(t);
  const i = shape >= 300 ? 3 : Math.floor(shape / 100), r = shape - 100 * i, a = comp(i, t, warp);
  return r ? a + (comp(i + 1, t, warp) - a) * r * 0.01 : a;
}

// the first oscillator as the bass plays it: the wave at the note, its sub-octave and its 2nd harmonic (levels in 0..1), over two turns
export function osc1(t, wave, warp, level, sub, harm) {
  return osc(t, wave * 100, warp) * level + Math.sin(TAU * (t * 0.5 + 0.25)) * sub + Math.sin(TAU * t * 2) * harm;
}
