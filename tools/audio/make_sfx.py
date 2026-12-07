#!/usr/bin/env python3
"""Synthesizes Kortnen DS sound effects (original, CC0-style: no samples used).

Writes 16-bit mono 16 kHz WAV files to the given directory. The names become
Maxmod IDs (SFX_<NAME>) through mmutil.

Usage: python3 tools/audio/make_sfx.py assets/sfx                 # Kortnen DS
       python3 tools/audio/make_sfx.py assets/sfx-raafn raafn     # Raafn DS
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


def square(freq, duration, decay, duty=0.25, vol=0.3, slide=0.0):
    """Chip pulse wave; `slide` bends the pitch by that factor per second."""
    n = int(RATE * duration)
    out, phase = [], 0.0
    for i in range(n):
        f = freq * (1.0 + slide) ** (i / RATE)
        phase = (phase + f / RATE) % 1.0
        out.append(vol * env(i, n, 0.001, decay) * (1.0 if phase < duty else -1.0))
    return out


def sweep_noise(duration, start_cut, end_cut, decay, seed):
    """Noise through a low-pass that opens or closes: whooshes and swipes."""
    rnd = random.Random(seed)
    n = int(RATE * duration)
    out, lp = [], 0.0
    for i in range(n):
        cut = start_cut + (end_cut - start_cut) * i / n
        lp += cut * (rnd.uniform(-1, 1) - lp)
        out.append(lp * env(i, n, 0.01, decay))
    return out


def thump(freq, duration, decay, drop=40.0, vol=0.8):
    n = int(RATE * duration)
    out, phase = [], 0.0
    for i in range(n):
        t = i / RATE
        phase += 2 * math.pi * freq * (0.5 + math.exp(-t * drop)) / RATE
        out.append(vol * math.sin(phase) * math.exp(-t / decay))
    return out


def ui_sounds():
    """Menu navigation, shared by both games (chip blips)."""
    return {
        "move": square(1568, 0.035, 0.012, 0.25, 0.3),
        "back": mix(square(784, 0.05, 0.02, 0.5, 0.25), at(0.05, square(523, 0.07, 0.03, 0.5, 0.25))),
    }


def raafn_sounds():
    return {
        "confirm": mix(square(784, 0.05, 0.02, 0.25, 0.28), at(0.05, square(1175, 0.09, 0.04, 0.25, 0.28))),
        # An attack swinging through the air.
        "whoosh": sweep_noise(0.16, 0.05, 0.35, 0.06, 11),
        # A punch landing: dry smack.
        "hit": mix(noise_burst(0.08, 0.02, 0.7, 12), thump(140, 0.1, 0.03)),
        # A kick landing: heavier, lower.
        "heavyhit": mix(noise_burst(0.12, 0.03, 0.5, 13), thump(90, 0.18, 0.06, vol=1.0)),
        # Blocked: a short metallic clank.
        "block": mix(square(1960, 0.07, 0.015, 0.5, 0.25), square(2610, 0.06, 0.012, 0.5, 0.15),
                     noise_burst(0.03, 0.006, 0.8, 14)),
        # Knock-out: falling chip tone over a boom.
        "ko": mix(square(880, 0.6, 0.25, 0.5, 0.3, slide=-0.85), thump(60, 0.5, 0.18, vol=1.0)),
        # Round start: two bright notes and a high one ("Raaf!").
        "round": mix(square(659, 0.1, 0.05, 0.25, 0.3), at(0.12, square(659, 0.1, 0.05, 0.25, 0.3)),
                     at(0.24, square(1319, 0.35, 0.15, 0.25, 0.3))),
        # Match won / lost.
        "victory": mix(*(at(o, square(f, 0.18, 0.08, 0.25, 0.28)) for o, f in
                         ((0.0, 523), (0.1, 659), (0.2, 784), (0.3, 1047), (0.45, 1319)))),
        "defeat": mix(at(0.0, square(392, 0.25, 0.12, 0.5, 0.25)), at(0.2, square(330, 0.25, 0.12, 0.5, 0.25)),
                      at(0.4, square(262, 0.5, 0.25, 0.5, 0.25))),
        # Ice: a glassy falling sparkle (icicle, freezing).
        "ice": mix(*(at(o, square(f, 0.12, 0.05, 0.125, 0.18)) for o, f in
                     ((0.0, 2637), (0.04, 2093), (0.08, 1760), (0.12, 1397))),
                   noise_burst(0.05, 0.01, 0.9, 15)),
        # Magic: a rising shimmer (invisibility cap).
        "magic": mix(*(at(i * 0.035, square(f, 0.1, 0.05, 0.25, 0.16)) for i, f in
                       enumerate((523, 659, 784, 1047, 1319, 1568, 2093)))),
        # Ultimate: a long rising sweep that ends in a boom.
        "super": mix(square(220, 0.55, 0.5, 0.5, 0.22, slide=3.0),
                     at(0.5, thump(70, 0.4, 0.14, vol=1.0)), at(0.5, noise_burst(0.3, 0.1, 0.4, 16))),
    }


def normalize(samples, peak=0.7):
    m = max(abs(s) for s in samples) or 1.0
    return [s * peak / m for s in samples]


def main(out, game="kortnen"):
    if game == "raafn":
        write_all(out, {**ui_sounds(), **raafn_sounds()})
        return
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
    write_all(out, {**sounds, **ui_sounds()})


def write_all(out, sounds):
    for name, samples in sounds.items():
        write(f"{out}/{name}.wav", normalize(samples))
        print(f"{out}/{name}.wav {len(samples) / RATE:.2f}s")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "kortnen")
