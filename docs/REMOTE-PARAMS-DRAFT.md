# Remote sound control: parameter inventory (draft, M1)

**Status: M1 is built.** 123 settings (`P_NPARAMS`), 95 of them remote-only (`P_NRECIPE` onward in `app/dsp/amb.h`; the
table is `PARAMS[]` in `app/dsp/amb.c`, which is the source of truth: the names below are the plan, that table is what
exists). Every default is the constant it replaced and all eight pieces render byte-identical to before; `tests/host/amb_test.c`
checks that each remote-only setting changes the audio at one of its ends.

Left out on purpose: the pad's detune and vibrato (`inc[1]`/`ph[1]` and `vib` are computed and never used, so a param would do
nothing), the drums' pattern lengths (the screen draws them), the hats' left/right gains (not a pan law), the loops'
lengths (the screen draws them), the arc's period, the Echoplex's delay, and the control/source params (M2 and M4).


Each row is a hardcoded constant in `app/dsp/amb.c` that becomes a parameter. "Default" is the value that reproduces
today's sound. `Map` says how the integer value becomes the constant, so the default can be checked. All are
per piece unless marked **G** (global, like Tune and MIDI out today: add them to `global_par()` in `project.c`).

Only the 28 existing macros (`P_PAD` .. `P_HATS`) are on the device UI. Everything below is remote-only.

## Control (G)
| Param | Range | Default | Notes |
|---|---|---|---|
| Ctl channel | 1..16 | 16 | CC/NRPN in; scale-toggle notes move here from ch1 |
| CC out | off/on | on | echo changes back to the DAW/editor |
| Pad / Bells / Bass / Pulse source | Gen / MIDI / Both | Gen | M4: who plays the layer |
| Pad / Bells / Bass in-channel | 1..16 | 1 / 2 / 3 | Pulse stays ch10 (GM 36/42/46) |

## Pad (`render_pad`, `pad_coefs`, `breath`, `pad_bus`)
| Param | Constant now | Range / map | Default |
|---|---|---|---|
| Rise | 0.40 of the breath | 10..60 % | 40 |
| Hang end | 0.55 | 40..85 % (>= rise) | 55 |
| Fall end | 0.90 | 60..100 % (>= hang) | 90 |
| Breath length | `4.0 + 0.12*Swell` s base | 1..12 s | 4 |
| Detune | +-2.5 cents (0.99856/1.00144) | 0..30 c | 2.5 -> store in 0.1 c |
| Formant 1 Q | k 0.45 | 0.1..1.0 | 45 |
| Formant 2 Q | k 0.30 | 0.1..1.0 | 30 |
| Formant 2 mix | 0.5 | 0..100 % | 50 |
| Body (formant-1 low-pass) | 0.45 | 0..100 % | 45 |
| Waveform mix: triangle / saw / sine | 1.4 / 0.45 / 0.6 | 0..200 each | 140 / 45 / 60 |
| Rhodes index base | 0.04 | 0..0.4 | 4 |
| Rhodes index vs Bright | 0.1 | 0..0.4 | 10 |
| Rhodes index vs breath | 0.1 | 0..0.4 | 10 |
| Rhodes 2nd harmonic | 0.12 | 0..60 % | 12 |
| Pad low-pass base | 700 Hz | 200..4000 Hz | 700 |
| Spread | `PAD_PAN` +-0.55 / +-0.18 | 0..100 % | 100 |
| Register low / high | MIDI 48 / 77 | 36..60 / 65..90 | 48 / 77 |

Not exposed: `vib` is advanced in `pad_coefs` but never used, so the pad has no vibrato today. A real vibrato would be a
new feature, not a param.

## Bells (`bell_voice`, `render_bells`)
| Param | Constant now | Range / map | Default |
|---|---|---|---|
| Index max | 6.5 (x Bell tone squared) | 1..12 | 6.5 |
| Index floor | 0.15 | 0..1 | 0.15 |
| Index decay | 0.35 + 2.6*tone s | 0.1..6 s span | as now |
| Ring (t60) | 4.2 s at C4 | 1..10 s | 4.2 |
| Register tilt | 0.06 s per semitone | -0.1..0.2 | 0.06 |
| Strike | 0.0004 .. 0.0060 | 0.5..60 ms | as now |
| Octave chance | 0.08 | 0..60 % | 8 |
| Humanize | 2600 samples (59 ms) | 0..200 ms | 59 |
| Loop 1..4 pan | -0.6 / 0.35 / 0.7 / -0.25 | -100..100 | as now |
| Loop 1..4 register | 72 / 67 / 79 / 62 | 36..96 | as now |
| Loop 1..4 ratio offset | 0 / 0 / +1 / -1 | -2..+2 | as now |
| Loop 1..4 index and decay | `LOOP_IDX` / `LOOP_DEC` | 0.2..3.0 | as now |
| Ratio table | `RATIO` 1, 2, 3, 3.5, 4.77 | 5 x 0.5..8 | as now |

## Bass (`render_bass`)
| Param | Constant now | Range / map | Default |
|---|---|---|---|
| Fundamental / sub / 2nd | 0.75 / 0.45 / 0.12 | 0..100 % | 75 / 45 / 12 |
| Attack | 2.5 s | 0.01..8 s | 2.5 |
| Release | 4 s | 0.05..10 s | 4 |
| Reverb send | 0.08 | 0..50 % | 8 |
| Register | MIDI 36 + pc | 24..48 | 36 |

## Pulse (`drum_fire`, `render_hat`, `render_drums`)
| Param | Constant now | Range / map | Default |
|---|---|---|---|
| Kick sweep | 2.2x down to 1x | 1..6 x | 2.2 |
| Kick sweep speed | 0.0012 / sample | 0.0002..0.01 | 12 (x0.0001) |
| Kick decay | 0.45 s | 0.05..2 s | 0.45 |
| Kick root octave | MIDI 36 + root | 24..48 | 36 |
| Closed hat decay | 0.06 s | 0.01..0.4 s | 0.06 |
| Choke time | 0.02 s | 0.005..0.1 s | 0.02 |
| Hat noise vs metal | 0.6 vs 0.5 | 0..100 % | 55 |
| Hat metal ratios | `HAT_INC` 304 / 370 / 523 / 800 Hz | 4 x 100..2000 Hz | as now |
| Kick / closed / open level | x1.0 / 0.2 / 0.14 | 0..200 % | 100 / 20 / 14 |
| Kick / closed / open pan | 0 / +0.2 / -0.15 | -100..100 | as now |
| Pattern length N | 16 / 12 / 7 | 2..32 | as now |
| Pattern hits k, rotation | from Hits, `DRUM_ROT` | 0..N | as now |

`Hats` keeps driving the hat cutoff and open-hat decay. The new params offset from it.

## Space (`echoes`, plate)
| Param | Constant now | Range / map | Default |
|---|---|---|---|
| Echo feedback | 0.5 + 0.32*Size | 0..95 % | tied to Size until set |
| Plate decay | 0.6 + 0.375*Size | 0.3..0.995 | tied to Size until set |
| Plate damping | 0.45 | 0..95 % | 45 |
| Plate bandwidth | 0.6 | 0.1..1 | 60 |
| Plate mod depth | `EXC` | 0..200 % | 100 |
| Echoplex feedback | 0.55 | 0..90 % | 55 |
| Echoplex tone | 0.35 | 0.05..1 | 35 |
| Tape tone | 0.55 | 0.1..1 | 55 |
| Tape low cut | 0.03 | 0..0.3 | 3 |
| Wow | 0.003 | 0..2 % | 0.3 |
| Echo -> reverb | 0.35 | 0..100 % | 35 |
| Echo return / Echoplex return | 0.75 / 0.3 | 0..150 % | 75 / 30 |
| Reverb return | 1.3 | 0..200 % | 130 |
| Master drive | 0.36 into tanh | 0.1..1.5 | 36 |

## Generative
| Param | Constant now | Range | Default |
|---|---|---|---|
| Arc smoothing / period | 35 s; 50..150 s | 5..120 s; 20..600 s | as now |
| Bass rest chance | `0.3*Evolve + 0.25` | 0..100 % | as now |
| Loop rest chance | `0.15*Evolve + 0.15` | 0..100 % | as now |
| Chord-move weights | `W7` | 7 x 0..10 | as now |
| Loop lengths | 13 / 17 / 23 / 29 | 5..29 | as now |

About 110 params with the per-loop and per-drum ones counted individually. Over 128 so NRPN is needed, not just CC.
Size: `project_t` is 9 x (param count x 2 + 2) bytes. At 140 params that is about 2.6 KB, inside `PLAT_STORE_MAX` 3840.

## Prerequisites found while inventorying
1. **The render's command queue drops posts when full.** `QN` is 64 in `amb.c`, and `project_apply` posts every param at
   once. 28 today fits; about 140 would silently lose values on a piece change. Fix before adding params: a larger
   queue and `en_set` returning failure, or a bulk-apply path the render drains in one step.
2. **Bit-identical defaults** hold only where the integer mapping is exact (e.g. 0.45 stored as 45 then x 0.01f may be 1 ulp
   off). Check M1 against the M0 WAVs (`scratchpad/ref/m0`, run twice, deterministic) as bit-identical where possible and
   otherwise with a tiny RMS-difference bound, and say which.
3. **Echo feedback and plate decay are tied to Size.** Decoupling them needs a "tied" state so existing pieces keep their sound.
