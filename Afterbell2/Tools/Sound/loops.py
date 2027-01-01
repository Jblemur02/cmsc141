"""Music and air. The tunes are the game's own (tool_sounds --notes writes them down); recorded instruments play them. Everything runs in a circle, so no loop has a seam."""
import numpy as np

from kit import *

LANDS = ("crownreach", "cedar", "harbor", "ash", "white", "court", "delta", "ochre", "basalt", "orchard", "mirror", "stillwater")


def circle(x, kernel):
    """Reverb and filters for a loop: what rings past the end is there at the start."""
    n = len(x)
    k = np.concatenate([kernel, np.zeros(-len(kernel) % n)]).reshape(-1, n).sum(axis=0)
    return np.fft.irfft(np.fft.rfft(x) * np.fft.rfft(k), n)


def band(x, a, b, steep=2.0):
    f = np.maximum(np.fft.rfftfreq(len(x), 1 / R), 1.0)
    return np.fft.irfft(np.fft.rfft(x) / np.sqrt((1 + (a / f) ** (2 * steep)) * (1 + (f / b) ** (2 * steep))), len(x))


def drift(n, rng, turns, depth=1.0):
    """A slow, aimless curve between 0 and 1 that ends where it began."""
    t = np.arange(n) / n * 2 * np.pi
    y = sum(rng.uniform(0.4, 1.0) / (1 + 0.15 * k) * np.sin(k * t + rng.uniform(0, 6.28)) for k in range(1, turns + 1))
    y = (y - y.min()) / (y.max() - y.min())
    return 1 - depth + depth * y


def unit(x):
    return x / max(1e-9, np.sqrt((x * x).mean()))


# ---- Music ----

def score(path, fight, rng):
    """Turns written notes into players: (start, length, key, velocity, program, pan)."""
    rows = [l.split() for l in open(path, encoding="utf-8") if l.strip()]
    seconds, notes, swells, hall = float(rows[0][0]), [], [], (2.0, 0.6)
    for who, *v in rows[1:]:
        t, ln, f0, f1, amp, a, b = map(float, v)
        t = max(0.0, t + rng.normal(0, 0.005))
        k, soft = key(max(f0, 20.0)), rng.normal(0, 4)
        add = lambda prog, vel, pan=0.0, kk=None, l=None: notes.append((t, l or ln, k if kk is None else kk, vel + soft, prog, pan))
        if who == "P":
            if fight and a < 0.5:
                add(106, 62 + 58 * amp, -0.2, None, 0.35); add(48, 34 + 42 * amp, 0.1, k - 12 if k > 46 else k, 0.22)
            else:
                add(107, 44 + 82 * amp, -0.1 if k > 57 else 0.1, None, max(ln, 1.2))
        elif who == "F":
            add(77, 62 + 120 * amp, 0.3)
        elif who == "V":
            add(52, 44 + 100 * amp, -0.3 if len(notes) % 2 else 0.3, None, ln if fight else ln * 1.06)
        elif who == "D":
            add(116, 48 + 74 * amp, 0.2 if f0 > 85 else 0.0, 38 if f0 < 75 else 43 if f0 < 105 else 50 if f0 < 150 else 57, 1.0)
        elif who == "T":
            if ln > 1.6:
                add(43 if k < 44 else 48, 40 + 90 * amp, 0.1 if k < 44 else -0.2, None, ln * 0.96)
            elif f0 < 70:
                add(47, 60 + 80 * amp, 0.0, 36, 1.2)
        elif who == "B":
            add(14, 40 + 130 * amp, 0.0, k if k > 48 else k + 12, 5.0)
        elif who == "Z":
            add(112 if f0 > 900 else 15, 40 + 180 * amp, 0.4, None, 1.2)
        elif who == "W":
            add(12 if b == 0 and ln > 0.09 else 115, 40 + 130 * amp, 0.4, k if f0 > 250 else k + 7, 0.6)
        elif who == "G":
            add(8, 36 + 150 * amp, 0.2, None, 1.4)
        elif who == "S":
            add(115, 40 + 120 * amp, -0.4, 55 + (k - 60) * 0.5, 0.4)
        elif who == "L":
            notes.append((t, 0.6, 81, 40 + 160 * amp, -1, 0.3))
        elif who == "H":
            if ln < 0.12:
                notes.append((t, 0.1, 70, 30 + 190 * amp, -1, 0.3))
            elif a == 1:
                swells.append((t, ln, f0, f1, amp))
        elif who == "R":
            hall = (ln, amp)
    return seconds, notes, swells, hall


def music(id, path, band_, rng):
    fight = id.startswith(("fight_", "boss_"))
    seconds, notes, swells, (long, wet) = score(path, fight, rng)
    n = int(round(seconds * R))
    x = band_.play(notes, seconds + 9.0)
    x = np.concatenate([x, np.zeros((-len(x) % n, 2))]).reshape(-1, n, 2).sum(axis=0)
    for t, ln, f0, f1, amp in swells:
        w = air(min(ln, 12.0), max(f0, f1), rng, 0.5, 0.30, 0.6, 0.3) * amp * 0.10
        i = (int(t * R) + np.arange(len(w))) % n
        x[i, 0] += w; x[i, 1] += np.roll(w, 420)
    long = 4.6 if id == "title" else max(1.3, long * (0.8 if fight else 1.1))        # the title breathes out between its phrases
    out = np.stack([x[:, c] + db(-15 if fight else -7 if id == "title" else -11.5) * circle(0.7 * x[:, c] + 0.3 * x[:, 1 - c], tail(long, rng, 4200)) for c in (0, 1)], axis=1)
    out = np.stack([band(out[:, c], 34, 14000, 1.0) for c in (0, 1)], axis=1)
    return out, {"walk": -25.0, "titl": -24.0, "figh": -21.0, "boss": -20.0}[id[:4]]


# ---- Air ----

class Place:
    """The air of a place: one or two long recordings made there, walked through in a circle, and now and then a single sound from somewhere else."""

    def __init__(self, seconds, rng):
        self.n, self.rng = int(seconds * R), rng
        self.x = np.zeros((self.n, 2))

    def walk(self, x, longest=17.0, over=3.5):
        """Pieces of the recording in changing order, each melting into the next over seconds, until the circle is closed. No piece follows itself."""
        o = int(over * R)
        piece = min(int(longest * R), int(0.72 * len(x)))
        count = max(3, int(np.ceil(self.n / (piece - o))))
        step = self.n / count
        long = int(step) + o
        up, down = np.sin(np.linspace(0, np.pi / 2, o)), np.cos(np.linspace(0, np.pi / 2, o))
        room_ = len(x) - long - 1
        y, last = np.zeros(self.n), -1.0
        first = at = None
        for i in range(count):
            # The third part of the recording that is furthest from the last one and, at the end, from the first.
            tries = self.rng.uniform(0, 1, 12)
            far = [min(abs(t - last) if last >= 0 else 1, abs(t - first) if i == count - 1 else 1) for t in tries]
            at = tries[int(np.argmax(far))]
            first = at if first is None else first
            last = at
            p = x[int(at * room_):int(at * room_) + long].copy()
            p[:o] *= up; p[-o:] *= down
            np.add.at(y, (int(i * step) + np.arange(long)) % self.n, p)
        return y

    def bed(self, name, level, low=60, high=16000, a=0.0, b=None, k=1.0, wide=0.38, even=0.0):
        """What is always there. Two walks through the same recording, one more to the left, one more to the right. `even` takes the swell out of what was recorded in squalls."""
        x = rec(name)[int(a * R):int(b * R) if b else None]
        x = lp(hp(x if k == 1.0 else speed(x, k), low), high, 1)[int(0.1 * R):]
        if even:
            slow = np.sqrt(np.maximum(1e-12, signal.fftconvolve(x * x, np.hanning(int(2.5 * R)) / (1.25 * R), "same")))
            x = x * (slow / np.median(slow)) ** -even
        l, r = self.walk(x), self.walk(x)
        m = np.cos(wide), np.sin(wide)
        both = np.stack([l * m[0] + r * m[1], r * m[0] + l * m[1]], axis=1)
        self.x += both / np.sqrt((both ** 2).mean()) * db(level)
        return self

    def now_and_then(self, name, cuts, count, level, far_=0.0, low=200, k=(0.97, 1.03), high=14000):
        """Single sounds at any moment, left or right, through as much distance as asked. Never two at once."""
        order = [cuts[i % len(cuts)] for i in range(count)]
        for i, (a, b) in enumerate(order):
            s = rec(name)[max(0, int((a - 0.03) * R)):int((b + 0.12) * R)]
            s = fade(lp(hp(speed(s, self.rng.uniform(*k)), low), high, 1), 0.03)
            z = int(0.1 * R); s[-z:] *= 0.5 + 0.5 * np.cos(np.pi * np.arange(z) / z)
            if far_:
                s = lp(room(s, 1.0 + 1.5 * far_, -8 + 5 * far_, self.rng, 3200), 7500 - 4500 * far_, 1)
            s = s / max(1e-9, abs(s).max())
            pan, g = self.rng.uniform(0.15, 0.85), db(level + self.rng.uniform(-5, 0))
            at = int((i + self.rng.uniform(0.1, 0.75)) / count * self.n)
            j = (at + np.arange(len(s))) % self.n
            np.add.at(self.x[:, 0], j, s * g * np.cos(pan * np.pi / 2)); np.add.at(self.x[:, 1], j, s * g * np.sin(pan * np.pi / 2))
        return self


GULLS = [(2.7, 5.8), (6.8, 7.6), (12.3, 14.8), (1.2, 2.5), (17.5, 18.3)]
BIRDS = [(2.95, 3.7), (13.85, 14.3), (14.75, 16.2), (19.3, 21.9)]
FROGS = [(0.25, 0.7), (2.25, 3.5), (6.95, 7.9), (9.75, 11.6)]
CHIMES = [(1.9, 4.5), (4.5, 7.3), (9.4, 14.5)]


def ambience(land, rng):
    """Names are recordings in Source, levels are decibels against the loudest bed."""
    p = Place(50.0, rng)
    if land == "crownreach":            # a shower under an awning, big drops on wet paving
        p.bed("air_231686", 0, 150, b=19).bed("air_50061", -5, 200, 9000, b=15)
    elif land == "cedar":               # wind in the branches, birds a few trees away, one woodpecker
        p.bed("air_238039", 0, 110, 6000, even=0.3).bed("air_415286", -3, 150, 9000, 1, 24, even=0.6).now_and_then("air_427085", BIRDS, 6, -3, 0.5).now_and_then("air_434196", [(2.9, 6.2)], 1, -9, 0.9)
    elif land == "harbor":              # waves against a stone wall with small boats, gulls
        p.bed("air_323781", 0, 90).bed("air_43778", -5, 120, 14000).now_and_then("air_322855", GULLS, 5, -4, 0.6, 500)
    elif land == "ash":                 # wind over bare ground, embers
        p.bed("air_17144", 0, 70, 9000, even=0.4).bed("air_3202", -6, 150)
    elif land == "white":               # winter wind in the mountains
        p.bed("air_17144", 0, 60, 9000, even=0.3).bed("air_333900", -4, 80, 9000)
    elif land == "court":               # wind and a few chimes
        p.bed("air_17144", 0, 90, 9000, even=0.5).now_and_then("air_426309", CHIMES, 4, -2, 0.5, 500)
    elif land == "delta":               # frogs, crickets, slow water
        p.bed("air_344679", -3, 120, 9000).bed("air_38574", 0, 120).bed("air_18678", -8, 500)
    elif land == "ochre":               # nothing but wind
        p.bed("air_238039", 0, 60, 9000)
    elif land == "basalt":              # surf far below, wind over the rim
        p.bed("air_392647", 0, 60, 2000, even=0.4).bed("air_17144", -3, 80, 8000, even=0.5)
    elif land == "orchard":             # birds, leaves, bees
        p.bed("air_415971", 0, 150).bed("air_17350", -8, 150).bed("air_268928", -5, 150, 8000, 1, 26).now_and_then("air_427085", BIRDS, 5, 0, 0.3)
    elif land == "mirror":              # soft surf, light wind
        p.bed("air_39052", 0, 70, 9000, b=24, even=0.2).bed("air_333900", -9, 80)
    else:                               # crickets and frogs by a lake, water at the edge
        p.bed("air_363112", 0, 120).bed("air_43778", -4, 150, 8000, 7, 20).now_and_then("air_98121", FROGS, 6, -4, 0.7)
    # Rain, a harbour and a lake at night cover footsteps sooner than wind does, so they are quieter.
    return p.x, {"crownreach": -30.5, "harbor": -31.5, "stillwater": -32.0, "ash": -29.0, "orchard": -28.0, "delta": -28.0}.get(land, -27.0)


class Made:
    """A stretch of weather, in stereo, bent into a circle."""

    def __init__(self, seconds, rng):
        self.n, self.rng = int(seconds * R), rng
        self.x = np.zeros((self.n, 2))

    def lay(self, l, r, level):
        s = max(1e-9, np.sqrt((l * l + r * r).mean() / 2))
        self.x[:, 0] += l / s * db(level); self.x[:, 1] += r / s * db(level)
        return self

    def wind(self, f, level, gusts=5, depth=0.7, whistle=0.0):
        g = drift(self.n, self.rng, gusts, depth)
        both = []
        for c in (0, 1):
            raw = self.rng.standard_normal(self.n)
            g2 = 0.7 * g + 0.3 * drift(self.n, self.rng, gusts * 2, depth)
            y = unit(band(raw, f * 0.25, f, 1.0)) * g2 + 0.45 * unit(band(raw, f, f * 3.2, 1.2)) * g2 ** 2.2
            if whistle:
                y += whistle * unit(band(raw, f * 2.6, f * 2.9, 6.0)) * g2 ** 4
            both.append(y)
        return self.lay(*both, level)


def other(id, rng):
    if id == "slide_loop":
        m = Mix(2.0, True).add(grains(["default_sand_footstep.1", "default_sand_footstep.2", "default_sand_footstep.3", "default_gravel_dig.2"], 2.0, 170, rng, None, 0.7, 1.05, 0.12, True))
        return m.x, -24.0
    p = Made(6.0, rng).wind(620, 0, 3, 0.35).wind(2200, -10, 4, 0.4)
    return p.x.mean(axis=1), -23.0


def average(x):
    """How loud a loop is over its whole length."""
    m = x if x.ndim == 1 else np.sqrt((x ** 2).mean(axis=1))
    return 10 * np.log10(max(1e-12, (band(m, 90, 12000, 1.0) ** 2).mean()))
