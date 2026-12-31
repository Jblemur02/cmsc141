"""Tools for building sounds out of recordings: cutting, filtering, layering, rooms, moving air and recorded instruments."""
import ctypes
import glob
import os
import zlib

import numpy as np
import soundfile as sf
from scipy import signal

R = 44100
SOURCE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Source")
_heard = {}


def dice(name):
    """The same name always throws the same dice."""
    return np.random.default_rng(zlib.crc32(name.encode()))


def db(v):
    return 10.0 ** (v / 20.0)


def rec(name):
    """A recording, mono, at our rate."""
    if name not in _heard:
        x, rate = sf.read(glob.glob(os.path.join(glob.escape(SOURCE), name + ".*"))[0])
        x = x if x.ndim == 1 else x.mean(axis=1)
        x = x - x.mean()
        if rate != R:
            x = signal.resample_poly(x, R, rate)
        _heard[name] = x / max(1e-9, abs(x).max())
    return _heard[name].copy()


def trim(x, share=0.10, before=0.002):
    """Starts just before the first moment that counts."""
    at = int(np.argmax(abs(x) > share * abs(x).max()))
    return x[max(0, at - int(before * R)):]


def speed(x, k):
    """Faster and higher (k above 1) or slower and deeper."""
    up, down = 200, max(1, int(round(200 * k)))
    return x if up == down else signal.resample_poly(x, up, down)


def lp(x, f, n=2):
    return signal.sosfilt(signal.butter(n, min(f, R * 0.45), "low", fs=R, output="sos"), x, axis=0)


def hp(x, f, n=2):
    return signal.sosfilt(signal.butter(n, f, "high", fs=R, output="sos"), x, axis=0)


def bp(x, a, b, n=2):
    return lp(hp(x, a, n), b, n)


def fade(x, attack=0.001, hold=0.0, decay=None, length=None):
    """Shapes a cut: a soft start, a hold, a natural fall, and no click at the end."""
    if length:
        x = x[:int(length * R)]
    n = len(x)
    t = np.arange(n) / R
    e = np.ones(n)
    a = max(1, int(attack * R))
    e[:a] = 0.5 - 0.5 * np.cos(np.pi * np.arange(min(a, n)) / a)
    if decay:
        e *= np.where(t > hold, np.exp(-(t - hold) / decay), 1.0)
    z = min(n, int(0.012 * R))
    e[n - z:] *= np.linspace(1.0, 0.0, z)
    return x * e


def events(name, share=0.35, apart=0.30, length=0.6):
    """The single splashes or steps inside a longer recording."""
    key = (name, share, apart, length)
    if key not in _heard:
        x = rec(name)
        e = np.convolve(x * x, np.hanning(int(0.02 * R)), "same")
        peaks, _ = signal.find_peaks(e, height=e.max() * share * share, distance=int(apart * R))
        _heard[key] = [x[max(0, p - int(0.03 * R)):p + int(length * R)] for p in peaks]
    return _heard[key]


class Mix:
    """Layers, each brought to full scale first and then set by a level in decibels."""

    def __init__(self, seconds, loop=False):
        self.x = np.zeros(int(seconds * R))
        self.loop = loop

    def add(self, x, t=0.0, level=0.0, whole=True):
        if len(x) == 0:
            return self
        if whole:
            x = x / max(1e-9, abs(x).max())
            z = min(int(0.15 * R), len(x) // 4)                # no layer stops dead
            x[len(x) - z:] *= 0.5 + 0.5 * np.cos(np.pi * np.arange(z) / max(1, z))
        i, n = int(t * R), len(self.x)
        if self.loop:
            x = np.concatenate([x, np.zeros(-len(x) % n)]).reshape(-1, n).sum(axis=0) if len(x) > n else np.concatenate([x, np.zeros(n - len(x))])
            self.x += np.roll(x, i % n) * db(level)
        elif i < n:
            x = x[:n - i]
            self.x[i:i + len(x)] += x * db(level)
        return self


def noise(seconds, rng):
    return rng.standard_normal(int(seconds * R))


def modes(freqs, amps, decays, seconds, rng):
    """What a struck thing sings: its own pitches, each dying in its own time."""
    t = np.arange(int(seconds * R)) / R
    x = np.zeros(len(t))
    for f, a, d in zip(freqs, amps, decays):
        if f < R * 0.45:
            x += a * np.sin(2 * np.pi * f * t + rng.uniform(0, 6.28)) * np.exp(-t / d)
    return x * np.minimum(1.0, t / 0.0004)


def blade(f, ring, seconds, rng, bright=0.62):
    """A steel bar free at both ends. Every mode is a close pair, and that is the shimmer of real steel."""
    ratio = np.array([1.0, 2.756, 5.404, 8.933, 13.34])
    fs, amps, ds = [], [], []
    for i, r in enumerate(ratio):
        off = rng.uniform(0.0015, 0.005)
        for s in (-off, off):
            fs.append(f * r * (1 + s) * rng.uniform(0.985, 1.015)); amps.append(bright ** i * rng.uniform(0.6, 1.0)); ds.append(ring / r ** 0.75)
    return modes(fs, amps, ds, seconds, rng)


def through(x, freqs, decays, rng, dry=0.25):
    """Lets a knock pass through a body: a plank, a hollow hoof, a barrel."""
    body = modes(freqs, 1.0 / np.arange(1, len(freqs) + 1) ** 0.6, decays, max(decays) * 6, rng)
    y = signal.fftconvolve(x, body)
    y /= max(1e-9, abs(y).max())
    y[:len(x)] += dry * x / max(1e-9, abs(x).max())
    return y


def thud(f, decay, rng, seconds=None):
    """The weight behind a blow: a body that gives and stops."""
    t = np.arange(int((seconds or decay * 7) * R)) / R
    f1 = f * rng.uniform(0.95, 1.05)
    ph = 2 * np.pi * np.cumsum(f1 * (0.62 + 0.9 * np.exp(-t / 0.018))) / R
    x = np.sin(ph) * np.exp(-t / decay) * np.minimum(1, t / 0.002)
    return x + 0.35 * lp(rng.standard_normal(len(t)), 260, 2) * np.exp(-t / (decay * 0.6))


def air(seconds, f, rng, at=0.5, width=0.30, low=0.35, rough=0.25):
    """Something fast going past: the pitch and the loudness of the rush both follow its speed."""
    n, hop, size = int(seconds * R), 128, 512
    frames = n // hop + 1
    k = (np.arange(frames) * hop / n - at) / width
    v = np.exp(-0.5 * k * k) * np.where(k < 0, 1.0, np.exp(-0.25 * k * k))
    shake = lp(rng.standard_normal(frames * 8), 5200, 1)[::8]
    v = np.clip(v * (1 + rough * 0.5 * shake / max(1e-9, shake.std())), 0, None)
    fr = np.fft.rfftfreq(size, 1 / R)
    win = np.hanning(size)
    x = np.zeros(n + size)
    raw = rng.standard_normal(n + size)
    for i in range(frames):
        a = i * hop
        if v[i] < 0.01:
            continue
        c = f * (0.35 + 0.65 * v[i])
        shape = 1 / (1 + (np.log2(np.maximum(fr, 20) / c) / 0.75) ** 4) + low / (1 + (np.log2(np.maximum(fr, 20) / (c * 0.28)) / 0.9) ** 4)
        x[a:a + size] += np.fft.irfft(np.fft.rfft(raw[a:a + size] * win) * shape, size) * win * v[i] ** 2.4
    return x[:n]


def cloth(seconds, rng, bursts=3):
    """Sleeves and straps."""
    x = bp(noise(seconds, rng), 700, 5200, 1)
    t = np.arange(len(x)) / R
    e = np.zeros(len(x))
    for _ in range(bursts):
        c, w = rng.uniform(0.12, 0.8) * seconds, rng.uniform(0.018, 0.05)
        e += rng.uniform(0.4, 1.0) * np.exp(-0.5 * ((t - c) / w) ** 2)
    grain = np.clip(1 + 0.8 * lp(rng.standard_normal(len(x)), 90, 1) / 0.06, 0.1, 3)
    return fade(x * e * grain, 0.004)


def grains(names, seconds, count, rng, shape=None, low=0.8, high=1.25, length=0.12, loop=False, cut=None):
    """A texture out of many small pieces of recordings: a scrape, rubble, rain."""
    m = Mix(seconds, loop)
    for i in range(count):
        x = rec(names[int(rng.integers(len(names)))])
        n = int(length * R)
        a = int(rng.integers(0, max(1, len(x) - n)))
        g = speed(x[a:a + n], rng.uniform(low, high))
        g = g * np.hanning(len(g))
        t = (i + rng.uniform(0, 1)) / count * seconds
        m.add(g, t, 20 * np.log10(max(1e-3, (shape(t / seconds) if shape else 1.0) * rng.uniform(0.35, 1.0))), whole=False)
    return m.x if cut is None else bp(m.x, *cut)


def tail(seconds, rng, bright=5200.0):
    """The answer of a place: dense, soft, and losing its top first."""
    n = int(seconds * 1.6 * R)
    t = np.arange(n) / R
    raw = rng.standard_normal(n)
    y = lp(raw, 420, 2) * np.exp(-6.9 * t / (seconds * 1.1)) + bp(raw, 420, 2600, 1) * np.exp(-6.9 * t / seconds) + 0.7 * bp(raw, 2600, bright, 1) * np.exp(-6.9 * t / (seconds * 0.5))
    y *= np.minimum(1, t / 0.012)
    return y / np.sqrt((y * y).sum())


def room(x, seconds, wet, rng, bright=5200.0, extend=True):
    y = signal.fftconvolve(x, tail(seconds, rng, bright)) * db(wet)
    n = len(y) if extend else len(x)
    out = np.zeros(n)
    out[:min(n, len(x))] = x[:n]
    return out + y[:n]


def loudness(x):
    """The loudest twentieth of a second as an ear weighs it, in decibels."""
    m = x if x.ndim == 1 else np.sqrt((x ** 2).mean(axis=1))
    y = hp(m, 120, 1) + 0.6 * hp(m, 1800, 1)
    e = np.convolve(y * y, np.ones(int(0.05 * R)) / int(0.05 * R), "same")
    return 10 * np.log10(max(1e-12, e.max()))


def finish(x, level, seconds=None, loop=False):
    """Brings a sound to its level. Peaks round off instead of clipping."""
    if not loop:
        x = hp(x, 28, 2)
        if seconds:
            x = x[:int(seconds * R)]
        quiet = np.where(abs(x) > abs(x).max() * 0.0012)[0]
        x = x[:min(len(x), (quiet[-1] if len(quiet) else 0) + int(0.02 * R))]
        z = min(len(x), int(0.03 * R))
        x = x.copy()
        x[len(x) - z:] *= 0.5 + 0.5 * np.cos(np.pi * np.arange(z) / z)
    x = x * db(level - loudness(x))
    over = abs(x) > 0.7
    return np.where(over, np.sign(x) * (0.7 + 0.27 * np.tanh((abs(x) - 0.7) / 0.27)), x)


# ---- Recorded instruments ----

class Band:
    """Plays notes on the instruments of a sound font."""
    _lib = None

    def __init__(self, font):
        lib = Band._lib = Band._lib or ctypes.CDLL("libfluidsynth.so.3")
        for f in ("new_fluid_settings", "new_fluid_synth"):
            getattr(lib, f).restype = ctypes.c_void_p
        self.s = ctypes.c_void_p(lib.new_fluid_settings())
        lib.fluid_settings_setnum(self.s, b"synth.sample-rate", ctypes.c_double(R))
        lib.fluid_settings_setnum(self.s, b"synth.gain", ctypes.c_double(0.5))
        for key, v in ((b"synth.reverb.active", 0), (b"synth.chorus.active", 0), (b"synth.dynamic-sample-loading", 1), (b"synth.polyphony", 512)):
            lib.fluid_settings_setint(self.s, key, v)
        self.y = ctypes.c_void_p(lib.new_fluid_synth(self.s))
        self.font = lib.fluid_synth_sfload(self.y, os.fsencode(font), 0)
        if self.font < 0:
            raise RuntimeError("cannot read " + font)

    def play(self, notes, seconds):
        """`notes` holds (start, length, key, velocity, program, pan). Drum notes carry program -1. Returns stereo."""
        lib = Band._lib
        lib.fluid_synth_system_reset(self.y)
        seats = {}
        for n in notes:
            seat = (n[4], round(n[5], 1))
            if seat in seats:
                continue
            ch = 9 if n[4] < 0 else [c for c in range(16) if c != 9][len([s for s in seats if s[0] >= 0]) % 15]
            seats[seat] = ch
            lib.fluid_synth_program_select(self.y, ch, self.font, 128 if n[4] < 0 else 0, max(0, n[4]))
            lib.fluid_synth_cc(self.y, ch, 10, int(64 + 63 * n[5]))
        todo, held = [], {}
        for s, l, k, v, p, pan in sorted(notes, key=lambda n: n[0]):
            ch, key = seats[(p, round(pan, 1))], int(np.clip(round(k), 0, 127))
            # A string struck again ends its last note, or the end of the last note would silence the new one.
            old = held.get((ch, key))
            if old is not None and todo[old][0] > int(s * R):
                todo[old] = (int(s * R), 0, ch, key, 0)
            todo.append((int(s * R), 1, ch, key, int(np.clip(v, 1, 127)))); todo.append((int((s + l) * R), 0, ch, key, 0))
            held[(ch, key)] = len(todo) - 1
        todo.sort(key=lambda e: (e[0], e[1]))
        out, at, total = [], 0, int(seconds * R)

        def run(n):
            if n > 0:
                buf = (ctypes.c_float * (2 * n))()
                lib.fluid_synth_write_float(self.y, n, buf, 0, 2, buf, 1, 2)
                out.append(np.frombuffer(buf, dtype=np.float32).reshape(-1, 2).astype(np.float64))
        for when, on, ch, key, v in todo:
            when = min(when, total)
            run(when - at); at = max(at, when)
            (lib.fluid_synth_noteon(self.y, ch, key, v) if on else lib.fluid_synth_noteoff(self.y, ch, key))
        run(total - at)
        return np.concatenate(out)


def key(f):
    return 69 + 12 * np.log2(f / 440.0)
