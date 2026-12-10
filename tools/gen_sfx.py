"""Generate the game's short sound effects into assets/sfx/ (stdlib only).

No CC0 pack could be downloaded non-interactively (kenney.nl answers 403 to
scripts), so the effects are synthesised here. Output is deterministic
(fixed RNG seed) and released under CC0 together with this script.

Usage:  python tools/gen_sfx.py
"""
import math
import random
import struct
import wave
from pathlib import Path

RATE = 22050
OUT = Path(__file__).resolve().parent.parent / "assets" / "sfx"


def envelope(i, n, attack=0.01, release=0.6):
    t = i / RATE
    a = min(1.0, t / attack) if attack > 0 else 1.0
    rel_start = n * (1.0 - release)
    r = 1.0 if i < rel_start else max(0.0, (n - i) / (n - rel_start))
    return a * r


def tone(freq0, freq1, dur, wave_fn=math.sin, vol=0.5, attack=0.005, release=0.7):
    n = int(RATE * dur)
    out, phase = [], 0.0
    for i in range(n):
        f = freq0 + (freq1 - freq0) * i / n
        phase += 2 * math.pi * f / RATE
        out.append(vol * envelope(i, n, attack, release) * wave_fn(phase))
    return out


def noise(dur, vol=0.5, lowpass=0.2, rng=None, release=0.9):
    rng = rng or random.Random(7)
    n = int(RATE * dur)
    out, y = [], 0.0
    for i in range(n):
        y += lowpass * (rng.uniform(-1, 1) - y)
        out.append(vol * envelope(i, n, 0.002, release) * y * 3)
    return out


def square(p):
    return 1.0 if math.sin(p) >= 0 else -1.0


def mix(*tracks):
    n = max(len(t) for t in tracks)
    return [sum(t[i] for t in tracks if i < len(t)) for i in range(n)]


def concat(*tracks):
    return [s for t in tracks for s in t]


def write(name, samples):
    OUT.mkdir(parents=True, exist_ok=True)
    with wave.open(str(OUT / f"{name}.wav"), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(
            struct.pack("<h", int(max(-1.0, min(1.0, s)) * 32000)) for s in samples))


def main():
    rng = random.Random(1234)
    write("click", tone(1400, 900, 0.05, vol=0.35))
    write("card", mix(noise(0.14, vol=0.25, lowpass=0.5, rng=rng), tone(500, 900, 0.12, vol=0.15)))
    write("hit", mix(noise(0.22, vol=0.6, lowpass=0.15, rng=rng), tone(180, 60, 0.2, vol=0.5)))
    write("block", mix(tone(320, 300, 0.25, square, vol=0.12), tone(640, 600, 0.25, vol=0.2),
                       noise(0.05, vol=0.2, lowpass=0.6, rng=rng)))
    write("buy", concat(tone(988, 988, 0.07, vol=0.3, release=0.3), tone(1319, 1319, 0.18, vol=0.3)))
    write("error", tone(220, 180, 0.18, square, vol=0.15))
    notes_win = [523, 659, 784, 1047]
    write("victory", concat(*[tone(f, f, 0.14 if k < 3 else 0.5, square, vol=0.12, release=0.4)
                              for k, f in enumerate(notes_win)]))
    notes_lose = [392, 330, 262, 196]
    write("defeat", concat(*[tone(f, f * 0.98, 0.2 if k < 3 else 0.6, vol=0.35, release=0.5)
                             for k, f in enumerate(notes_lose)]))


if __name__ == "__main__":
    main()
