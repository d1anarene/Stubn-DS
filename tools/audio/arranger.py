"""Arranger: turns song sections (melody, chords, patterns) into XM patterns.

See make_music.py for the notation."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import xm  # noqa: E402

CHANNELS = ["lead", "echo", "arp", "bass", "comp", "extra", "drums", "hats"]
CH = {name: i for i, name in enumerate(CHANNELS)}

QUALITIES = {  # name -> (third, fifth, seventh) in semitones above the root
    "": (4, 7, 10), "m": (3, 7, 10), "7": (4, 7, 10), "m7": (3, 7, 10), "maj7": (4, 7, 11),
    "dim": (3, 6, 9), "sus4": (5, 7, 10), "5": (7, 7, 12),
}
ARP_PARAM = {"": 0x47, "m": 0x37, "7": 0x4A, "m7": 0x3A, "maj7": 0x4B, "dim": 0x36,
             "sus4": 0x57, "5": 0x7C}
DEFAULT_VOLUME = {"lead": 64, "echo": 20, "arp": 24, "bass": 50, "comp": 30, "extra": 34,
                  "second": 42}
MAJOR_SCALE = (0, 2, 4, 5, 7, 9, 11)
DRUM = {"k": ("kick", 64), "s": ("snare", 50), "n": ("noise", 40)}
HAT = {"h": ("hat", 34), "o": ("openhat", 30), "x": ("cymbal", 40)}


def parse_chord(symbol):
    root = symbol[0]
    rest = symbol[1:]
    if rest[:1] in ("#", "b"):
        root += rest[0]
        rest = rest[1:]
    if rest not in QUALITIES:
        raise ValueError(f"unknown chord quality in {symbol!r}")
    semitone = xm.note_number(root + "0") - 1
    return semitone % 12, rest


def chord_rows(chords, bars, rows_per_bar):
    """Chord string -> list of (root semitone, quality) per row."""
    symbols = chords.split()
    if len(symbols) != bars:
        raise ValueError(f"{len(symbols)} chords for {bars} bars: {chords!r}")
    out = []
    for sym in symbols:
        parts = sym.split("-")
        rows_each = rows_per_bar // len(parts)
        for i, part in enumerate(parts):
            n = rows_each if i < len(parts) - 1 else rows_per_bar - rows_each * (len(parts) - 1)
            out += [parse_chord(part)] * n
    return out


def in_range(semitone, low):
    """Note number of `semitone` placed in the octave starting at note `low`."""
    n = low + (semitone - (low - 1)) % 12
    return n


def harmony_below(n, interval, key, chord):
    """The second voice under melody note `n`: a diatonic third ("3") or sixth
    ("6") below in `key`, as brass bands play their melodies. Notes outside
    the key take the nearest chord tone in that range instead."""
    tonic = parse_chord(key)[0]
    scale = [(tonic + d) % 12 for d in MAJOR_SCALE]
    steps, low, high = {"3": (2, 3, 5), "6": (5, 8, 9)}[interval]
    if n % 12 in [(x + 1) % 12 for x in scale]:  # note numbers start at C = 1
        degree = scale.index((n - 1) % 12)
        below = degree - steps
        octave = 0
        while below < 0:
            below += 7
            octave += 1
        pc = scale[below]
        m = n - ((n - 1 - pc) % 12)
        return m if n - m >= low else m - 12
    root, q = chord
    third, fifth, seventh = QUALITIES[q]
    tones = {(root + t) % 12 for t in (0, third, fifth, seventh if "7" in q else 0)}
    for d in range(low, high + 1):
        if (n - 1 - d) % 12 in tones:
            return n - d
    return n - low


def parse_melody(text, total_rows, where):
    """Melody tokens -> list per row of None / note number / 'off' / 'hold'."""
    rows = []
    last_dur = 4
    for token in text.replace("|", " ").split():
        name, _, dur = token.partition(":")
        d = int(dur) if dur else last_dur
        last_dur = d
        if name == "r":
            rows += ["off"] + [None] * (d - 1)
        elif name == "~":
            rows += [None] * d
        else:
            rows += [xm.note_number(name)] + [None] * (d - 1)
    if len(rows) != total_rows:
        raise ValueError(f"{where}: melody has {len(rows)} rows, section has {total_rows}")
    return rows


def ascii_title(title):
    """Module names are plain ASCII: "Törggelen" -> "Toerggelen"."""
    for k, v in {"ä": "ae", "ö": "oe", "ü": "ue", "Ä": "Ae", "Ö": "Oe", "Ü": "Ue",
                 "ß": "ss"}.items():
        title = title.replace(k, v)
    return title.encode("ascii", "replace").decode()


class Section:
    def __init__(self, bars, chords, lead=None, lead_inst="lead", echo=False, arp=None,
                 bass=None, bass_inst="bass", comp=None, comp_inst="pluck", extra=None,
                 extra_inst="bell", extra_octave=5, drums=None, fill=None, hats=None,
                 counter=None, counter_inst="thin", second=None, second_inst=None, key=None,
                 volumes=None):
        self.bars = bars
        self.chords = chords
        self.lead = lead
        self.lead_inst = lead_inst
        self.echo = echo
        self.arp = arp  # instrument name or None
        self.bass = bass
        self.bass_inst = bass_inst
        self.comp = comp
        self.comp_inst = comp_inst
        self.extra = extra
        self.extra_inst = extra_inst
        self.extra_octave = extra_octave
        self.drums = drums
        self.fill = fill
        self.hats = hats
        self.counter = counter  # second melody, played on the echo channel
        self.counter_inst = counter_inst
        self.second = second  # "3" / "6": melody in thirds or sixths (echo channel)
        self.second_inst = second_inst
        self.key = key
        self.volumes = dict(DEFAULT_VOLUME, **(volumes or {}))


class Song:
    def __init__(self, file, title, bpm, rows_per_bar=16, speed=6, loop=True):
        self.file = file
        self.title = title
        self.bpm = bpm
        self.rows_per_bar = rows_per_bar
        self.speed = speed
        self.loop = loop
        self.sections = {}
        self.arrangement = []  # (section name, options)
        self.loop_from = 0  # arrangement index the loop returns to

    def section(self, name, **kw):
        self.sections[name] = Section(**kw)

    def play(self, name, **options):
        self.arrangement.append((name, options))

    def loop_here(self):
        self.loop_from = len(self.arrangement)

    # ------------------------------------------------------------------
    def build(self):
        inst_names = list(xm.standard_instruments())
        palette = xm.standard_instruments()
        index = {name: i + 1 for i, name in enumerate(inst_names)}
        mod = xm.Module(ascii_title(self.title), len(CHANNELS), self.speed, self.bpm)
        mod.instruments = [palette[n] for n in inst_names]
        seen = {}
        for pos, (name, opt) in enumerate(self.arrangement):
            pat = self.render(self.sections[name], opt, index, f"{self.file}/{name}")
            last = pos == len(self.arrangement) - 1
            if last and self.loop:
                row = pat.cells[pat.rows - 1]
                free = next(c for c in reversed(row) if not c.fx and not c.param)
                free.fx, free.param = 0x0B, self.loop_from  # jump back: endless loop
            key = pat.encode()
            if key not in seen:
                seen[key] = len(mod.patterns)
                mod.patterns.append(pat)
            mod.order.append(seen[key])
        mod.restart = self.loop_from
        return mod

    def render(self, sec, opt, index, where):
        rpb = self.rows_per_bar
        rows = sec.bars * rpb
        tr = opt.get("transpose", 0)
        mute = set(opt.get("mute", ()))
        pat = xm.Pattern(rows, len(CHANNELS))
        chords = chord_rows(sec.chords, sec.bars, rpb)
        vol = sec.volumes

        def put(channel, row, note=0, inst=None, volume=None, fx=0, param=0):
            if channel in mute or row >= rows:
                return
            c = pat.cells[row][CH[channel]]
            if note:
                c.note = note
            if inst:
                c.inst = index[inst]
            if volume is not None:
                c.vol = 0x10 + max(0, min(64, volume))
            if fx or param:
                c.fx, c.param = fx, param

        def shifted(n):
            return n if n in (None, "off") else n + tr

        lead_inst = opt.get("lead_inst", sec.lead_inst)
        octave = 12 * opt.get("lead_octave", 0)
        if sec.lead and "lead" not in mute:
            for r, n in enumerate(parse_melody(sec.lead, rows, where)):
                if n == "off":
                    put("lead", r, xm.KEY_OFF)
                elif n is not None:
                    put("lead", r, shifted(n) + octave, lead_inst, vol["lead"])
            if opt.get("echo", sec.echo):
                delay = opt.get("echo_delay", 3)
                for r, n in enumerate(parse_melody(sec.lead, rows, where)):
                    if n == "off":
                        put("echo", r + delay, xm.KEY_OFF)
                    elif n is not None:
                        put("echo", r + delay, shifted(n) + octave, lead_inst, vol["echo"])
        second = opt.get("second", sec.second)
        if sec.lead and second and not opt.get("echo", sec.echo):
            if not sec.key:
                raise ValueError(f"{where}: a second voice needs the section's key")
            inst = opt.get("second_inst", sec.second_inst) or lead_inst
            for r, n in enumerate(parse_melody(sec.lead, rows, where)):
                if n == "off":
                    put("echo", r, xm.KEY_OFF)
                elif n is not None:
                    m = harmony_below(n, second, sec.key, chords[r])
                    put("echo", r, shifted(m) + octave, inst, vol["second"])
        elif sec.counter and not opt.get("echo", sec.echo):
            for r, n in enumerate(parse_melody(sec.counter, rows, where + " counter")):
                if n == "off":
                    put("echo", r, xm.KEY_OFF)
                elif n is not None:
                    put("echo", r, shifted(n), sec.counter_inst, vol["echo"] + 14)

        arp_inst = opt.get("arp", sec.arp)
        if arp_inst:
            prev = None
            for r, (root, q) in enumerate(chords):
                param = ARP_PARAM[q]
                if (root, q) != prev or r % rpb == 0:
                    put("arp", r, in_range(root + tr, xm.note_number("C4")), arp_inst,
                        vol["arp"], 0, param)
                else:
                    put("arp", r, fx=0, param=param)
                prev = (root, q)

        def tone(root, q, ch, low):
            third, fifth, seventh = QUALITIES[q]
            base = in_range(root + tr, low)
            return {"1": base, "3": base + third, "5": base + fifth, "7": base + seventh,
                    "8": base + 12}[ch]

        def line(channel, pattern, inst, low, volume):
            if not pattern:
                return
            if len(pattern) % rpb:  # one bar, or several bars that repeat
                raise ValueError(f"{where}: {channel} pattern is {len(pattern)} rows, "
                                 f"bar has {rpb}")
            for r in range(rows):
                ch = pattern[r % len(pattern)]
                root, q = chords[r]
                if ch == "-":
                    put(channel, r, xm.KEY_OFF)
                elif ch == "c":
                    put(channel, r, in_range(root + tr, xm.note_number("C4")), inst, volume, 0,
                        ARP_PARAM[q])
                    for k in (1, 2):
                        if r + k < rows and pattern[(r + k) % rpb] == ".":
                            put(channel, r + k, fx=0, param=ARP_PARAM[q])
                elif ch in "13578":
                    put(channel, r, tone(root, q, ch, low), inst, volume)

        line("bass", opt.get("bass", sec.bass), sec.bass_inst, xm.note_number("C2"), vol["bass"])
        line("comp", opt.get("comp", sec.comp), sec.comp_inst, xm.note_number("C4"), vol["comp"])
        line("extra", opt.get("extra", sec.extra), sec.extra_inst,
             xm.note_number(f"C{sec.extra_octave}"), vol["extra"])

        def beats(channel, pattern, fill, table):
            if not pattern:
                return
            for r in range(rows):
                bar_is_last = r >= rows - rpb
                p = fill if (fill and bar_is_last and opt.get("fill", True)) else pattern
                if len(p) != rpb:
                    raise ValueError(f"{where}: {channel} pattern length {len(p)}")
                ch = p[r % rpb]
                if ch in table:
                    inst, v = table[ch]
                    note = xm.note_number("C5") if inst != "noise" else xm.note_number("C6")
                    put(channel, r, note, inst, v)

        beats("drums", opt.get("drums", sec.drums), opt.get("fill_pattern", sec.fill), DRUM)
        beats("hats", opt.get("hats", sec.hats), None, HAT)
        return pat


