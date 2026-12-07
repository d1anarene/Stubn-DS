"""Writes FastTracker 2 (.xm) modules with synthesized chip instruments.

Maxmod (the DS sound library) plays XM modules from the sound bank, so the
soundtrack is plain tracker music: tiny looped waveforms (pulse, triangle,
saw) and a few baked drum samples, sequenced in patterns. Everything is
generated here, no samples are taken from anywhere.

Only the parts of the format the songs need are implemented: linear
frequency table, instruments with one sample and a volume envelope,
patterns with note / instrument / volume / effect columns.
"""
import math
import random
import struct

KEY_OFF = 97
NOTE_NAMES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def note_number(name):
    """'C4' -> XM note number (C-0 = 1). Accepts sharps ('F#3') and flats ('Bb3')."""
    letter = name[0].upper()
    semitone = NOTE_NAMES[letter]
    rest = name[1:]
    while rest and rest[0] in "#b":
        semitone += 1 if rest[0] == "#" else -1
        rest = rest[1:]
    octave = int(rest)
    n = octave * 12 + semitone + 1
    if not 1 <= n <= 96:
        raise ValueError(f"note out of range: {name}")
    return n


# ---------------------------------------------------------------------------
# Samples. One waveform period of 32 steps, played at the XM base rate of
# 8363 Hz, sounds at 261.3 Hz: C-4 within 2 cents, so no tuning is needed.

PERIOD = 32


def pulse(duty):
    high = max(1, round(PERIOD * duty))
    return [0.8 if i < high else -0.8 for i in range(PERIOD)]


def triangle():
    # 32-step staircase like the classic console triangle channel.
    steps = [15 - i for i in range(16)] + [i for i in range(16)]
    return [(s - 7.5) / 7.5 * 0.9 for s in steps]


def saw():
    return [(i / (PERIOD - 1) * 2 - 1) * 0.7 for i in range(PERIOD)]


def bell():
    # Sine with a little octave and twelfth: a glockenspiel / zither tone.
    out = []
    for i in range(PERIOD):
        t = 2 * math.pi * i / PERIOD
        out.append(0.62 * math.sin(t) + 0.22 * math.sin(2 * t) + 0.12 * math.sin(3 * t))
    return out


def lfsr_noise(length, short=False, seed=1):
    """Pseudo-random 1-bit noise as made by a 15-bit LFSR (7-bit when short)."""
    reg = seed or 1
    out = []
    for _ in range(length):
        bit = (reg ^ (reg >> 1)) & 1
        reg = (reg >> 1) | (bit << 14)
        if short:
            reg = (reg & ~(1 << 6)) | (bit << 6)
        out.append(0.7 if reg & 1 else -0.7)
    return out


RATE = 16726  # drum samples are baked at twice the base rate and played at C-5


def kick():
    n = int(RATE * 0.16)
    out, phase = [], 0.0
    for i in range(n):
        t = i / RATE
        freq = 48 + 170 * math.exp(-t * 38)
        phase += 2 * math.pi * freq / RATE
        out.append(math.sin(phase) * math.exp(-t * 15) * 0.95)
    return out


def snare():
    rnd = random.Random(7)
    n = int(RATE * 0.18)
    out, phase = [], 0.0
    for i in range(n):
        t = i / RATE
        phase += 2 * math.pi * 185 / RATE
        tone = math.sin(phase) * math.exp(-t * 30) * 0.5
        noise = rnd.uniform(-1, 1) * math.exp(-t * 17) * 0.6
        out.append(tone + noise)
    return out


def hat(length):
    noise = lfsr_noise(int(RATE * length), short=False, seed=0x2B)
    out, prev = [], 0.0
    for i, v in enumerate(noise):
        t = i / RATE
        hp = v - prev  # crude high-pass keeps it bright and thin
        prev = v
        out.append(hp * 0.45 * math.exp(-t / (length / 3.5)))
    return out


def to_int8(samples):
    return [max(-127, min(127, int(round(s * 127)))) for s in samples]


# ---------------------------------------------------------------------------
# Instruments


class Instrument:
    def __init__(self, name, samples, loop=True, volume=64, envelope=None, fadeout=0,
                 relative_note=0, vibrato=(0, 0, 0, 0), panning=128):
        self.name = name
        self.data = to_int8(samples)
        self.loop = loop
        self.volume = volume
        # Volume envelope: list of (tick, 0..64); sustain index or None.
        self.envelope = envelope
        self.fadeout = fadeout
        self.relative_note = relative_note
        self.vibrato = vibrato  # (type, sweep, depth, rate)
        self.panning = panning

    def encode(self):
        env = self.envelope
        points = env[0] if env else []
        sustain = env[1] if env else None
        header = struct.pack("<I22sBH", 263, self.name.encode()[:22], 0, 1)
        body = struct.pack("<I", 40)
        body += bytes(96)  # every key uses sample 0
        env_bytes = b"".join(struct.pack("<HH", t, v) for t, v in points)
        body += env_bytes.ljust(48, b"\0")
        body += bytes(48)  # panning envelope
        env_type = 0
        if points:
            env_type |= 1
            if sustain is not None:
                env_type |= 2
        body += struct.pack("<BBBBBBBB", len(points), 0, sustain or 0, 0, 0, 0, 0, 0)
        body += struct.pack("<BB", env_type, 0)
        body += struct.pack("<BBBB", *self.vibrato)
        body += struct.pack("<HH", self.fadeout, 0)
        inst = (header + body).ljust(263, b"\0")
        length = len(self.data)
        loop_type = 1 if self.loop else 0
        sample = struct.pack("<IIIBbBBbB22s", length, 0, length if self.loop else 0, self.volume,
                             0, loop_type, self.panning, self.relative_note, 0,
                             self.name.encode()[:22])
        delta, prev = bytearray(), 0
        for v in self.data:
            delta.append((v - prev) & 0xFF)
            prev = v
        return inst + sample + bytes(delta)


def blend(a, b, mix):
    """`mix` of waveform a plus the rest of b: a pulse rounded off by a triangle."""
    return [mix * x + (1 - mix) * y for x, y in zip(a, b)]


def swell():
    """Horn attack: a short breath in, then a steady tone."""
    return ([(0, 34), (3, 64), (8, 54), (9, 54)], 3)


def plucked(sustain_level, decay_ticks):
    return ([(0, 64), (2, 56), (decay_ticks, sustain_level)], None)


def held(level=52):
    return ([(0, 64), (3, level), (4, level)], 2)


def standard_instruments():
    """The shared chip palette; songs refer to these by name."""
    lead_env = ([(0, 60), (4, 50), (40, 40), (41, 40)], 3)
    return {
        "lead": Instrument("lead pulse 25", pulse(0.25), envelope=lead_env, fadeout=1400,
                           vibrato=(0, 24, 3, 6)),
        "thin": Instrument("lead pulse 12", pulse(0.125), envelope=lead_env, fadeout=1400,
                           vibrato=(0, 24, 3, 6)),
        "square": Instrument("square", pulse(0.5), envelope=held(44), fadeout=2000, volume=52),
        "arp": Instrument("arp pulse 25", pulse(0.25), envelope=held(38), fadeout=3000, volume=44),
        "saw": Instrument("chip saw", saw(), envelope=lead_env, fadeout=1200, volume=50,
                          vibrato=(0, 20, 4, 7)),
        "bass": Instrument("triangle bass", triangle(), envelope=held(64), fadeout=3000),
        "pluckbass": Instrument("pluck bass", pulse(0.5), envelope=plucked(20, 14), fadeout=2400,
                                volume=46),
        "bell": Instrument("bell", bell(), envelope=([(0, 64), (6, 40), (40, 10), (90, 0)], None),
                           volume=56),
        "pluck": Instrument("pluck", pulse(0.25), envelope=plucked(6, 10), volume=48),
        # Drums are baked at twice the base rate: trigger them at C-5.
        "kick": Instrument("kick", kick(), loop=False),
        "snare": Instrument("snare", snare(), loop=False, volume=50),
        "hat": Instrument("hat", hat(0.05), loop=False, volume=36),
        "openhat": Instrument("open hat", hat(0.22), loop=False, volume=30),
        "noise": Instrument("noise", lfsr_noise(1024, seed=0x51), envelope=plucked(0, 18),
                            volume=34),
        # Brass band ("Blasmusik"): soft-attack horns, a short tuba, off-beat
        # chords and a cymbal.
        "flugel": Instrument("flugelhorn", blend(pulse(0.25), triangle(), 0.55),
                             envelope=swell(), fadeout=1600, vibrato=(0, 64, 3, 5), volume=60),
        "tenorhorn": Instrument("tenor horn", blend(pulse(0.5), triangle(), 0.45),
                                envelope=swell(), fadeout=1600, vibrato=(0, 64, 2, 5),
                                volume=58),
        "tuba": Instrument("tuba", triangle(), envelope=([(0, 64), (4, 58), (22, 34)], None),
                           fadeout=2600),
        "offbeat": Instrument("off-beat horn", blend(pulse(0.5), triangle(), 0.5),
                              envelope=([(0, 50), (2, 62), (6, 40), (11, 0)], None), volume=50),
        "cymbal": Instrument("cymbal", hat(0.45), loop=False, volume=22),
    }


# ---------------------------------------------------------------------------
# Modules


class Cell:
    __slots__ = ("note", "inst", "vol", "fx", "param")

    def __init__(self, note=0, inst=0, vol=0, fx=0, param=0):
        self.note, self.inst, self.vol, self.fx, self.param = note, inst, vol, fx, param

    def empty(self):
        return not (self.note or self.inst or self.vol or self.fx or self.param)


class Pattern:
    def __init__(self, rows, channels):
        if not 1 <= rows <= 256:
            raise ValueError(f"pattern rows out of range: {rows}")
        self.rows = rows
        self.cells = [[Cell() for _ in range(channels)] for _ in range(rows)]

    def encode(self):
        data = bytearray()
        for row in self.cells:
            for c in row:
                if c.empty():
                    data.append(0x80)
                    continue
                flags = 0x80
                fields = []
                for bit, value in enumerate((c.note, c.inst, c.vol, c.fx, c.param)):
                    if value:
                        flags |= 1 << bit
                        fields.append(value)
                data.append(flags)
                data.extend(fields)
        return struct.pack("<IBHH", 9, 0, self.rows, len(data)) + bytes(data)


class Module:
    def __init__(self, name, channels, speed=6, bpm=125):
        self.name = name
        self.channels = channels
        self.speed = speed
        self.bpm = bpm
        self.patterns = []
        self.order = []
        self.restart = 0
        self.instruments = []

    def encode(self):
        if len(self.order) > 256:
            raise ValueError("order list too long")
        out = b"Extended Module: " + self.name.encode()[:20].ljust(20, b" ") + b"\x1a"
        out += b"Stubn DS make_music".ljust(20, b" ")
        out += struct.pack("<H", 0x0104)
        header = struct.pack("<IHHHHHHHH", 276, len(self.order), self.restart, self.channels,
                             len(self.patterns), len(self.instruments), 1, self.speed, self.bpm)
        header += bytes(self.order).ljust(256, b"\0")
        out += header
        for p in self.patterns:
            out += p.encode()
        for inst in self.instruments:
            out += inst.encode()
        return out
