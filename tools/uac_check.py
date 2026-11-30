#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Check a capture of the FM-1's USB audio input made with a tone bench build (FM1B_UAC_TONE=1 ./build.sh).

  uac_check.py capture.wav

2 channels (the stereo master): L and R are triangles of period 100 frames, in antiphase. 11 channels (the stems):
channel c (1..11) is a triangle of period 99 + c frames. Every frame must be the one the tone gives after the one
before it, so a lost, repeated or inserted frame shows exactly: where (seconds), which channel, how many frames out.
(A jump is shown modulo the tone's period.) A clean capture reports no glitches. Record at the FM-1's own rate and channel count, with nothing resampling:
  arecord -D hw:CARD=FM1,DEV=0 -c 11 -f S16_LE -r 44100 -d 20 t.wav
"""
import sys
import wave

import numpy as np


def one_period(ch, c):
    """one period of the tone of channel c (0-based) in a capture of ch channels, as the firmware makes it"""
    if ch == 2:
        ph = np.arange(100)
        q = np.where(ph < 50, ph, 100 - ph) if c == 0 else np.where(ph < 50, 50 - ph, ph - 50)
        return q * 1000 - 25000
    per = 100 + c
    h = per // 2
    ph = np.arange(per)
    q = np.where(ph < h, ph, per - ph)
    return q * (24000 // h) - 12000


def check(x, tone):
    """glitches of one channel: [(frame, frames the stream jumped by)]; the stream is re-aligned after each"""
    per = len(tone)
    n = len(x)
    out = []
    i = 0
    cur = None
    while i < n:
        if cur is None:                               # align: the phase whose next frames match the capture
            win = x[i:i + 24]
            m = len(win)
            best = None
            for ph in range(per):
                idx = (ph + np.arange(m)) % per
                if np.array_equal(tone[idx], win):
                    best = ph
                    break
            if best is None:
                i += 1
                continue
            cur = best
        if x[i] != tone[cur]:
            # the tone was left: how far ahead (positive: frames lost) the stream is now
            win = x[i:i + 24]
            found = None
            for d in range(-per // 2, per // 2 + 1):
                idx = (cur + d + np.arange(len(win))) % per
                if np.array_equal(tone[idx], win):
                    found = d
                    break
            out.append((i, found))
            cur = None
            continue
        cur = (cur + 1) % per
        i += 1
    return out


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    w = wave.open(sys.argv[1])
    ch, rate = w.getnchannels(), w.getframerate()
    a = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, ch).astype(np.int64)
    a = a[int(rate * 0.5):]                           # the start (the recorder opening) is skipped
    if ch not in (2, 11):
        sys.exit(f"{ch} channels: this checks the stereo master (2) or the 11 stems")
    bad = 0
    for c in range(ch):
        g = check(a[:, c], one_period(ch, c))
        if g:
            bad += 1
            print(f"channel {c + 1}: {len(g)} glitches; first: " +
                  ", ".join(f"{(i / rate + 0.5):.3f}s (phase jumped {d:+d} of {len(one_period(ch, c))})" if d is not None else f"{(i / rate + 0.5):.3f}s (not the tone)"
                            for i, d in g[:6]))
        else:
            print(f"channel {c + 1}: clean")
    print("no glitches" if not bad else f"{bad} of {ch} channels have glitches")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
