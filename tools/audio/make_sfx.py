#!/usr/bin/env python3
"""Synthesizes Kortnen DS sound effects (original, CC0-style: no samples used).

Writes 16-bit mono 16 kHz WAV files to the given directory. The names become
Maxmod IDs (SFX_<NAME>) through mmutil.

Usage: python3 tools/audio/make_sfx.py assets/sfx
"""
import math
import random
import struct
import sys
import wave

RATE = 16000


def write(path, samples):
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", max(-32767, min(32767, int(s * 32767)))) for s in samples))


def env(i, n, attack=0.005, decay=None):
    t = i / RATE
    a = min(1.0, t / attack) if attack > 0 else 1.0
    d = math.exp(-t / decay) if decay else 1.0 - i / n
    return a * d


def noise_burst(duration, decay, cutoff, seed):
    rnd = random.Random(seed)
    n = int(RATE * duration)
    out, lp = [], 0.0
    alpha = cutoff
    for i in range(n):
        lp += alpha * (rnd.uniform(-1, 1) - lp)  # one-pole low-pass: softer, papery
        out.append(lp * env(i, n, 0.002, decay))
    return out


def tone(freq, duration, decay, harmonics=(1.0, 0.3, 0.1), vol=0.4):
    n = int(RATE * duration)
    return [vol * env(i, n, 0.004, decay) *
            sum(h * math.sin(2 * math.pi * freq * (k + 1) * i / RATE) for k, h in enumerate(harmonics))
            for i in range(n)]


def mix(*tracks):
    n = max(len(t) for t in tracks)
    return [sum(t[i] if i < len(t) else 0.0 for t in tracks) for i in range(n)]


def at(offset, track):
    return [0.0] * int(RATE * offset) + track


def normalize(samples, peak=0.7):
    m = max(abs(s) for s in samples) or 1.0
    return [s * peak / m for s in samples]


def main(out):
    sounds = {
        # A card landing on felt: short soft thump with paper noise.
        "card": mix(noise_burst(0.07, 0.015, 0.35, 1), tone(120, 0.06, 0.02, (1.0,), 0.5)),
        # A trick swept off the table: longer, darker swish.
        "collect": noise_burst(0.22, 0.07, 0.12, 2),
        # UI click: tiny wooden tick.
        "click": mix(noise_burst(0.025, 0.004, 0.6, 3), tone(1800, 0.02, 0.004, (1.0,), 0.3)),
        # Knocking on the table to raise ("Bieten"): two knuckle knocks.
        "knock": mix(*(at(o, mix(tone(190, 0.08, 0.02, (1.0, 0.5), 0.8), noise_burst(0.03, 0.006, 0.5, 4)))
                       for o in (0.0, 0.11))),
        # Your turn: soft bell.
        "turn": tone(1320, 0.35, 0.12, (1.0, 0.25, 0.08), 0.35),
        # Hand/match won: rising major arpeggio.
        "win": mix(*(at(o, tone(f, 0.4, 0.15, (1.0, 0.3), 0.35)) for o, f in ((0.0, 523), (0.09, 659), (0.18, 784), (0.27, 1047)))),
        # Hand lost: two falling notes.
        "lose": mix(at(0.0, tone(392, 0.35, 0.14, (1.0, 0.3), 0.35)), at(0.16, tone(311, 0.45, 0.18, (1.0, 0.3), 0.35))),
    }
    for name, samples in sounds.items():
        write(f"{out}/{name}.wav", normalize(samples))
        print(f"{out}/{name}.wav {len(samples) / RATE:.2f}s")


if __name__ == "__main__":
    main(sys.argv[1])
