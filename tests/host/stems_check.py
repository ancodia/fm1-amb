#!/usr/bin/env python3
"""The stems the simulator recorded (tests/scenarios/stems.amb): 11 channels, 16-bit, 44.1 kHz; the pad's on its two
channels, a mute silences it, and nothing clips."""
import struct, sys, wave

def stems(path):
    w = wave.open(path)
    assert w.getnchannels() == 11 and w.getsampwidth() == 2 and w.getframerate() == 44100, (path, w.getparams())
    n = w.getnframes()
    d = struct.unpack("<%dh" % (n * 11), w.readframes(n))
    return n, [d[c::11] for c in range(11)]

def rms(x):
    return (sum(v * v for v in x) / max(len(x), 1)) ** 0.5

d = sys.argv[1]
n, ch = stems(d + "/stems_all.wav")
assert n > 44100 * 5, n
r = [rms(c) for c in ch]
print("rms by channel (all):", " ".join("%.0f" % v for v in r))
assert r[0] > 20 and r[1] > 20, "the pad is on its channels 1-2"
assert any(v > 20 for v in r[5:]), "a drum track has sound"
assert max(max(c) for c in ch) < 32767 and min(min(c) for c in ch) > -32768, "no clipping"
n2, ch2 = stems(d + "/stems_padmute.wav")
tail = [c[len(c) // 3:] for c in ch2[:2]]          # past the mute's 40 ms ramp (and the fade)
r2 = [rms(c) for c in tail]
print("pad muted:", " ".join("%.1f" % v for v in r2))
assert all(v < 2 for v in r2), "a muted pad is silent on its stem"
print("stems ok")
