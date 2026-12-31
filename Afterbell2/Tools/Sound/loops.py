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

    def rain(self, level, thick=1.0, top=9000):
        """Thousands of single drops, near and far, over the hiss of all the others."""
        drips = [fade(speed(e[int(0.02 * R):], k), 0.0005, 0.002, 0.012, 0.07) for k in (1.3, 1.8, 2.5) for e in events("default_water_footstep.2")[:3]]
        drips += [fade(bp(noise(0.02, self.rng), a, b), 0.0003, 0.0004, d) for a, b, d in ((900, 5200, 0.0020), (2000, 9000, 0.0012), (400, 2600, 0.0035))]
        both = []
        for c in (0, 1):
            y = 0.55 * unit(band(self.rng.standard_normal(self.n), 900, top, 1.0)) * (0.85 + 0.15 * drift(self.n, self.rng, 7))
            for d in drips:
                hits = np.zeros(self.n)
                at = self.rng.integers(0, self.n, int(self.n / R * 95 * thick))
                np.add.at(hits, at, np.minimum(self.rng.lognormal(0.0, 0.9, len(at)), 4.0) * self.rng.choice([-1, 1], len(at)))
                y += 0.42 * unit(circle(hits, d))
            both.append(band(y, 180, top, 1.0))
        return self.lay(*both, level)

    def water(self, level, k=1.0, a=250, b=6500, names=(1, 2, 3, 4)):
        both = []
        for c in (0, 1):
            y = np.zeros(self.n)
            pieces = [speed(rec("env_sounds_water.%d" % i), k * self.rng.uniform(0.94, 1.06)) for i in names]
            t = int(self.rng.integers(0, self.n)); done = 0
            while done < self.n:
                p = pieces[int(self.rng.integers(len(pieces)))]
                e = int(min(1.4 * R, len(p) / 3)); w = np.ones(len(p)); w[:e] = np.sin(np.linspace(0, np.pi / 2, e)); w[-e:] = np.cos(np.linspace(0, np.pi / 2, e))
                np.add.at(y, (t + np.arange(len(p))) % self.n, p * w); t += len(p) - e; done += len(p) - e
            both.append(band(y, a, b, 1.0))
        return self.lay(*both, level)

    def surf(self, level, waves=4, f=900):
        both = []
        env = np.zeros(self.n)
        t = np.arange(self.n) / self.n
        for i in range(waves):
            c = (i + self.rng.uniform(-0.12, 0.12)) / waves
            d = (t - c + 0.5) % 1.0 - 0.5
            env += self.rng.uniform(0.6, 1.0) * np.where(d < 0, np.exp(d * waves * 5.0), np.exp(-d * waves * 2.2))
        for c in (0, 1):
            raw = self.rng.standard_normal(self.n)
            e = np.roll(env, int(0.12 * R) * c)
            both.append(unit(band(raw, 60, f, 1.0)) * (0.25 + e) + 0.5 * unit(band(raw, f, 7500, 1.0)) * np.roll(e, int(0.7 * R)) ** 1.6)
        return self.lay(*both, level)

    def fire(self, level, name="fire_large", b=5000):
        both = []
        for c in (0, 1):
            p = rec(name); y = np.zeros(self.n); t = done = 0
            while done < self.n:
                e = int(1.2 * R); w = np.ones(len(p)); w[:e] = np.sin(np.linspace(0, np.pi / 2, e)); w[-e:] = np.cos(np.linspace(0, np.pi / 2, e))
                np.add.at(y, (t + c * 40000 + np.arange(len(p))) % self.n, p * w); t += len(p) - e; done += len(p) - e
            both.append(band(y, 120, b, 1.0))
        return self.lay(*both, level)

    def now_and_then(self, make, count, level, far_=0.0):
        """Single sounds at any moment, left or right, through as much distance as asked."""
        for _ in range(count):
            s = make(); s = s / max(1e-9, abs(s).max())
            if far_:
                s = lp(room(s, 1.2 + 2.0 * far_, -6, self.rng, 2600), 5200 - 4000 * far_, 1); s = s / max(1e-9, abs(s).max())
            pan, g = self.rng.uniform(0.15, 0.85), db(level) * self.rng.uniform(0.4, 1.0)
            i = (int(self.rng.integers(self.n)) + np.arange(len(s))) % self.n
            np.add.at(self.x[:, 0], i, s * g * np.cos(pan * np.pi / 2)); np.add.at(self.x[:, 1], i, s * g * np.sin(pan * np.pi / 2))
        return self


def ambience(land, rng):
    p = Place(26.0, rng)
    drip = lambda a=0.8, b=1.7: (lambda: fade(speed(trim(rec("amb_waterdrip_2")), rng.uniform(a, b)), 0.001, 0.02, 0.06, 0.3))
    crow = lambda: speed(rec("misc_crow"), rng.uniform(0.86, 1.0))
    creak = lambda: bp(speed(rec("doors_door_open"), rng.uniform(0.45, 0.7)), 150, 2200)
    knock = lambda: lp(speed(trim(rec("default_dig_choppy.3")), rng.uniform(0.45, 0.6)), 900)
    leaves = lambda: fade(speed(rec("default_dig_snappy"), rng.uniform(0.6, 1.0)), 0.05, 0.05, 0.08)
    chime = lambda: speed(rec("perc_bell2"), rng.choice([1.5, 1.68, 2.0, 2.25]))[:int(1.5 * R)]
    bell = lambda: speed(rec("perc_bell"), 0.42)
    stone = lambda: speed(trim(rec("default_dig_cracky.%d" % rng.integers(1, 4))), rng.uniform(0.5, 0.9))
    if land == "crownreach":            # steady rain on tile and stone, full gutters, a bell somewhere
        p.rain(0).water(-15, 1.05, 500, 5200).wind(330, -11, 4, 0.5).now_and_then(drip(), 46, -4).now_and_then(chime, 3, -15, 0.3).now_and_then(bell, 1, -7, 0.9)
    elif land == "cedar":               # tall trees breathing, a stream further down
        p.wind(620, 0, 5, 0.75).water(-10, 0.95, 300, 4200).now_and_then(leaves, 12, -9).now_and_then(crow, 2, -11, 0.9).now_and_then(drip(1.0, 1.9), 14, -9).now_and_then(creak, 2, -15, 0.4)
    elif land == "harbor":              # rain on open water, hulls and ropes
        p.surf(0, 5, 700).rain(-7, 0.6, 7000).water(-9, 0.8, 200, 3000).wind(300, -5, 4, 0.6).now_and_then(knock, 9, -5).now_and_then(creak, 6, -9).now_and_then(crow, 1, -12, 0.8)
    elif land == "ash":                 # heat under the ground
        p.wind(260, 0, 4, 0.7).fire(-10, "fire_large", 3400).fire(-9, "env_sounds_lava.1", 900).now_and_then(stone, 6, -10, 0.6)
    elif land == "white":               # a hard wind over snow
        p.wind(520, 0, 6, 0.8, 0.16).wind(1900, -13, 7, 0.9).now_and_then(leaves, 8, -14)
    elif land == "court":               # height, and nothing under it
        p.wind(240, 0, 4, 0.8, 0.07).wind(900, -12, 6, 0.9).now_and_then(chime, 5, -13, 0.6).now_and_then(bell, 1, -11, 1.0)
    elif land == "delta":               # reeds and slow water, small lives in both
        t = np.arange(int(0.13 * R)) / R
        cricket = lambda: np.tile(np.sin(2 * np.pi * rng.uniform(4100, 4600) * t) * np.hanning(len(t)) * (np.sin(2 * np.pi * 31 * t) > 0), 5)
        p.water(0, 0.8, 200, 3600).wind(700, -4, 5, 0.7).now_and_then(leaves, 16, -9).now_and_then(cricket, 16, -21).now_and_then(drip(0.6, 1.2), 26, -7).now_and_then(knock, 5, -8)
    elif land == "ochre":               # sand on the move
        p.wind(420, 0, 5, 0.85, 0.05).wind(3200, -12, 7, 0.95).now_and_then(lambda: air(0.3, 500, rng, 0.4, 0.25, 0.9), 6, -8)
    elif land == "basalt":              # a pit: wind across the top, stones that let go
        p.wind(230, 0, 4, 0.7).now_and_then(stone, 12, -7, 0.7).now_and_then(creak, 4, -10, 0.5).now_and_then(lambda: speed(trim(rec("default_place_node_metal.1")), rng.uniform(0.8, 0.9)), 8, -12, 0.9)
    elif land == "orchard":             # leaves, and fruit that falls
        p.wind(800, 0, 5, 0.75).now_and_then(leaves, 24, -7).now_and_then(knock, 5, -10).now_and_then(chime, 2, -18, 0.6)
    elif land == "mirror":              # surf on salt
        p.surf(0, 3, 1100).wind(480, -6, 4, 0.6).now_and_then(lambda: speed(trim(rec("default_ice_dig.2")), rng.uniform(0.8, 1.3)), 10, -13)
    else:                               # a lake that hardly moves
        p.water(0, 0.7, 150, 2200).wind(240, -3, 3, 0.6).now_and_then(knock, 8, -5).now_and_then(creak, 5, -9, 0.2).now_and_then(drip(0.5, 0.9), 14, -7).now_and_then(bell, 1, -6, 1.0)
    return p.x, -26.0


def other(id, rng):
    if id == "slide_loop":
        m = Mix(2.0, True).add(grains(["default_sand_footstep.1", "default_sand_footstep.2", "default_sand_footstep.3", "default_gravel_dig.2"], 2.0, 170, rng, None, 0.7, 1.05, 0.12, True))
        return m.x, -24.0
    p = Place(6.0, rng).wind(620, 0, 3, 0.35).wind(2200, -10, 4, 0.4)
    return p.x.mean(axis=1), -23.0


def average(x):
    """How loud a loop is over its whole length."""
    m = x if x.ndim == 1 else np.sqrt((x ** 2).mean(axis=1))
    return 10 * np.log10(max(1e-12, (band(m, 90, 12000, 1.0) ** 2).mean()))
