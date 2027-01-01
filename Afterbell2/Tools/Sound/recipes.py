"""What every sound is made of. A recipe returns samples and the level (loudest moment, in decibels) it is brought to."""
import numpy as np
from scipy.signal import iirpeak, lfilter

import blows
import deeds
from kit import *


def signal_peak(f, width):
    return iirpeak(min(f, R * 0.45), 1.0 / width, fs=R)


TAKES = "abcdefghijkl"
STEP = -19.0         # real steps are all peak: much louder than this and their tops would be cut off


def pick(rng, stem, n):
    return "%s.%d" % (stem, int(rng.integers(1, n + 1)))


def drop(rng, long=0.05, bottom=700, top=6500, k=(0.85, 1.2)):
    """A little water thrown up."""
    e = events(pick(rng, "default_water_footstep", 3))
    return fade(bp(speed(e[int(rng.integers(len(e)))], rng.uniform(*k)), bottom, top), 0.008, 0.03, long, 0.42)


def sole(rng, k=(0.70, 0.92), top=2700):
    """A leather sole on something hard."""
    return hp(lp(speed(trim(rec(pick(rng, "default_hard_footstep", 3))), rng.uniform(*k)), top), 90)


def sand(rng, k=(0.85, 1.12), top=4200):
    return lp(speed(rec(pick(rng, "default_sand_footstep", 3)), rng.uniform(*k)), top)


def gravel(rng, k=(0.8, 1.1)):
    return speed(trim(rec(["default_gravel_dig.1", "default_gravel_dig.2", "default_gravel_dug.1", "default_gravel_dug.2", "default_gravel_dug.3"][int(rng.integers(5))])), rng.uniform(*k))


def plank(x, rng, f=104.0, dry=0.25):
    j = f * rng.uniform(0.9, 1.12)
    return through(x, [j, j * 1.74, j * 2.9, j * 4.4, j * 7.1], [0.052, 0.040, 0.026, 0.016, 0.009], rng, dry)


def chop(rng, k=(0.8, 1.1), top=2400):
    return lp(speed(trim(rec(pick(rng, "default_dig_choppy", 3))), rng.uniform(*k)), top)


# ---- Feet ----

SLOT = 0.7


def foot(who, take, k=1.0, kind="feet_"):
    """One whole step of somebody who really walked there: heel, toe, floor and place as the microphone had them. Slot after slot in one file."""
    x = rec(kind + who)
    n = int(SLOT * R)
    i = take % (len(x) // n)
    y = x[i * n:(i + 1) * n]
    # Where somebody took fewer than twelve steps, the same ones come back a little higher.
    k *= 1.0 + 0.05 * (take // (len(x) // n))
    y = y / max(1e-9, abs(y).max())
    return y if k == 1.0 else speed(y, k)


def step(floor, take, rng):
    """Mostly one recording for each floor and as little as possible done to it: layers and filters made the steps before these sound like drums."""
    m = Mix(SLOT)
    if floor == "tile":
        m.add(lp(foot("50725", take), 7500, 1))
    elif floor == "stone":
        m.add(foot("235470", take))
    elif floor == "wet":
        m.add(foot("348753", take)).add(hp(foot("194993", take), 900, 1), 0.006, -11)
    elif floor == "wood":
        m.add(foot("273399", take))
    elif floor == "leaf":
        m.add(foot("179339", take))
    elif floor == "grass":
        m.add(foot("155920", take))
    elif floor == "root":
        m.add(foot("213209", take)).add(lp(foot("179339", take + 5), 5200, 1), 0.01, -9)
    elif floor == "ash":
        m.add(lp(foot("210866", take, 0.94), 4200, 1)).add(lp(foot("160605", take + 3, 0.9), 3000, 1), 0.0, -7)
    elif floor == "snow":
        m.add(foot("160605", take))
    elif floor == "salt":
        m.add(foot("398778", take, 1.06)).add(foot("160605", take + 4, 1.1), 0.0, -8)
    elif floor == "grit":
        m.add(foot("267499", take))
    elif floor == "sand":
        m.add(lp(foot("319225", take, 0.94), 6000, 1)).add(hp(lp(foot("160605", take + 6, 0.95), 5000, 1), 500, 1), 0.01, -12)
    elif floor == "mud":
        m.add(lp(foot("210866", take, 0.9), 4200, 1)).add(foot("36362", take), 0.0, -7)
    elif floor == "silt":
        m.add(lp(foot("319225", take, 0.9), 4800, 1)).add(foot("36362", take + 5, 1.05), 0.01, -12)
    elif floor == "water":
        m.add(foot("194993", take))
    else:  # wire, and everything else of metal
        m.add(foot("273117", take)).add(lp(foot("50724", take, 1.1), 5000, 1), 0.0, -15)
    return m.x, STEP


def horse(who, take, k=1.0):
    return foot(who, take, k, "horse_")


def hoof(floor, take, rng):
    """One hoof of a real horse: a pair on cobbles, one that gallops over turf, one on a riding ground."""
    m = Mix(SLOT)
    if floor in ("", "wet", "wood"):
        m.add(horse("75091", take) if floor != "wood" else lp(horse("75091", take, 0.86), 2400, 1))
        if floor == "wet":
            m.add(hp(foot("194993", take), 700, 1), 0.006, -12)
        if floor == "wood":
            m.add(foot("273399", take, 0.72), 0.0, -4)
    elif floor == "soft":
        m.add(horse("14618", take)).add(horse("321943", take), 0.0, -4)
    elif floor == "sand":
        m.add(lp(horse("321943", take, 0.95), 4500, 1)).add(lp(foot("319225", take, 0.8), 4000, 1), 0.0, -8)
    elif floor == "snow":
        m.add(foot("160605", take, 0.8)).add(lp(horse("321943", take), 2500, 1), 0.0, -3)
    else:
        m.add(lp(horse("321943", take, 0.9), 3200, 1)).add(foot("36362", take, 0.9), 0.0, -5)
    return m.x, -17.0


def paw(hard, take, rng):
    """Soft and heavy: a bare foot's weight, and on stone a hint of claws."""
    m = Mix(0.5).add(lp(foot("319225", take, 1.1), 2200, 1))
    if hard:
        m.add(hp(foot("273117", take, 1.5), 1800, 1), 0.0, -15)
    return m.x, -22.0


# ---- Echoes, arts and what wakes ----


def fights(id, rng):
    m = Mix(3.0)
    cut = lambda n, s=1.0, d=0.08, f=0: fade(hp(speed(trim(rec(n)), s), f) if f else speed(trim(rec(n)), s), 0.0005, 0.01, d)
    if id in ("echo", "echo_hit"):
        m.add(air(0.7, 1300, rng, 0.45, 0.28, 0.3), 0.0, -3 if id == "echo" else -9).add(speed(rec("perc_bell2"), 1.5)[:int(1.4 * R)], 0.0, -8)
        if id == "echo_hit":
            m.add(cut("default_break_glass.3", 1.1, 0.10, 900), 0.0, -2).add(flesh(rng, False), 0.0, -2)
        return room(m.x, 1.3, -15, rng), -14.0 if id == "echo" else -11.0
    if id == "awaken":
        m = Mix(4.5).add(lp(rec("ambi_dark_woosh"), 3400)[int(0.6 * R):], 0.0, -4).add(speed(rec("perc_bell"), 0.62), 0.62, -2).add(NOTES(116, 41, 122, 1.2, 2.2), 0.62, 0).add(thud(48, 0.4, rng), 0.62, 0).add(NOTES(52, 62, 100, 2.0, 3.4), 0.62, -9).add(rec("drum_splash_soft"), 0.62, -14)
        return room(m.x, 2.2, -14, rng), -9.5
    if id == "awaken_end":
        return room(m.add(rec("drum_cymbal_soft")[::-1], 0.0, -14).add(lp(rec("ambi_swoosh"), 2200), 0.0, -2).add(speed(rec("perc_bell"), 0.5), 0.1, -9).x, 1.6, -16, rng), -13.5
    if id == "art":
        return room(m.add(air(0.55, 1100, rng, 0.5, 0.25, 0.5)).add(NOTES(116, 48, 100, 0.8, 1.2), 0.16, -5).add(speed(rec("perc_bell2"), 0.9)[:int(1.2 * R)], 0.12, -11).x, 1.1, -18, rng), -12.5
    if id == "fear":
        return room(m.add(NOTES(48, 43, 90, 1.2, 1.8), 0.0, -4).add(NOTES(48, 44, 90, 1.2, 1.8), 0.0, -4).add(NOTES(48, 49, 80, 1.2, 1.8), 0.0, -7).add(lp(rec("ambi_dark_woosh"), 1200)[int(0.5 * R):], 0.0, -2).x, 1.6, -15, rng), -13.0
    if id == "rewind":
        return room(m.add(rec("perc_bell2")[:int(1.0 * R)][::-1], 0.0, -4).add(rec("perc_swoosh")[::-1], 0.35, -3).x, 1.0, -18, rng), -13.5
    raise KeyError(id)


# What gives a blow away before it comes. Each keeps its own outline: number of beats, high or low, rising or falling.
def cues(id, rng):
    m = Mix(1.6)
    creak = lambda k: bp(speed(rec("doors_door_open"), k), 200, 4500)
    if id == "cue_none": m.add(cloth(0.35, rng, 3)).add(sand(rng, (0.8, 1.0), 2600), 0.05, -8)
    elif id == "cue_elbow": m.add(creak(1.2)).add(cloth(0.3, rng, 2), 0.0, -4).add(fade(hp(speed(rec("default_dig_metal"), 1.3), 1500), 0.001, 0, 0.03), 0.28, -8)
    elif id == "cue_taps":
        for i in range(3): m.add(plank(sole(rng, (0.9, 1.0), 3000), rng, 240, 0.4), 0.15 * i, -1.0 * (2 - i))
    elif id == "cue_lowbell": m = Mix(2.4).add(speed(rec("perc_bell"), 0.40)[:int(2.2 * R)])
    elif id == "cue_crouch": m.add(creak(0.62)).add(thud(70, 0.06, rng), 0.0, -5).add(sand(rng, (0.6, 0.7), 1600), 0.02, -5)
    elif id == "cue_inhale": m.add(fade(bp(noise(0.75, rng), 500, 2600, 1) * np.linspace(0.05, 1, int(0.75 * R)) ** 1.6, 0.05))
    elif id == "cue_arms": m.add(air(0.7, 380, rng, 0.6, 0.32, 0.9)).add(cloth(0.6, rng, 5), 0.0, -6)
    elif id == "cue_draw": m.add(fade(bp(noise(0.55, rng), 2400, 7600) * np.linspace(0.2, 1, int(0.55 * R)) ** 1.4, 0.05), 0.0, -6).add(blade(1650, 0.35, 0.9, rng, 0.5), 0.5, -7).add(creak(1.6), 0.0, -9)
    elif id == "cue_chant": m.add(NOTES(52, 45, 105, 0.9, 1.4), 0.0).add(NOTES(52, 46, 100, 0.9, 1.4), 0.0, -4)
    elif id == "cue_dive": m.add(air(0.65, 1900, rng, 0.75, 0.40, 0.2)).add(rec("perc_swoosh"), 0.25, -7)
    elif id == "cue_scrape":
        x = grains(["default_dig_metal", "default_tool_breaks.1", "fire_flint_and_steel", "default_gravel_dig.1"], 0.8, 70, rng, None, 0.8, 1.2, 0.10)
        m.add(hp(x, 700)).add(blade(1120, 0.25, 0.7, rng, 0.6), 0.1, -14)
    elif id == "cue_flash": m.add(blade(2650, 0.5, 1.2, rng, 0.6)).add(fade(hp(speed(rec("default_break_glass.2"), 1.1), 2000), 0.001, 0.02, 0.08), 0.0, -8)
    elif id == "cue_fan": m.add(rec("perc_snap"), 0.0, -2).add(cloth(0.3, rng, 3), 0.0, -3).add(air(0.3, 1300, rng, 0.3, 0.2), 0.02, -5)
    else: m.add(rec("perc_impact1")).add(thud(56, 0.14, rng), 0.0, 0).add(gravel(rng, (0.6, 0.8)), 0.03, -10)
    return room(m.x, 0.5, -23, rng), -12.0


# ---- Loading a gun, and herds ----

def arms(id, rng):
    m = Mix(3.4)
    cut = lambda n, s=1.0, d=0.08, f=0: fade(hp(speed(trim(rec(n)), s), f) if f else speed(trim(rec(n)), s), 0.0005, 0.01, d)
    click = lambda s=1.4, d=0.02: cut("default_dig_metal", s, d, 1100)
    if id == "powder": return m.add(chop(rng, (1.6, 1.8), 5000), 0.0, -4).add(grains(["default_sand_footstep.1", "default_sand_footstep.3"], 0.5, 60, rng, None, 1.3, 1.9, 0.05), 0.08, 0).x, -18.5
    if id == "ball":
        for i in range(4): m.add(click(1.0 - 0.08 * i, 0.03), 0.06 * i, -1.5 * i)
        return m.add(thud(150, 0.02, rng), 0.24, -5).x, -16.0
    if id == "ram":
        for i in range(3): m.add(bp(sand(rng, (1.1, 1.3), 5200), 700, 5000), 0.24 * i, -6).add(cut("default_metal_footstep.2", 1.3, 0.05), 0.24 * i + 0.12, 0).add(chop(rng, (0.9, 1.0), 2200), 0.24 * i + 0.12, -6)
        return m.x, -15.0
    if id == "dry": return m.add(click(1.2, 0.02)).add(chop(rng, (1.3, 1.5), 3000), 0.004, -6).x, -16.5
    if id == "gather": return m.add(cloth(0.3, rng, 3)).add(chop(rng, (1.7, 2.0), 5200), 0.12, -7).add(chop(rng, (1.7, 2.1), 5200), 0.18, -9).x, -18.0
    if id == "herd":
        for i in range(46): m.add(hoof("soft" if i % 3 else "", rng)[0], 0.06 * i + rng.uniform(0, 0.03), rng.uniform(-7, 0))
        return room(m.x, 0.8, -22, rng), -10.0
    if id == "gallop":
        for i in range(6):
            for j, off in enumerate((0.0, 0.10, 0.19)): m.add(lp(hoof("soft", rng)[0], 1500), 0.42 * i + off, -12 + 2 * i + (2 if j == 2 else 0))
        return room(m.x, 1.0, -17, rng, 2400), -13.5
    if id == "harness":
        for i in range(5): m.add(blade(1420, 0.16, 0.7, rng, 0.5), 0.46 * i, -4).add(click(1.7, 0.02), 0.46 * i + 0.02, -10).add(hoof("", rng)[0], 0.46 * i, -6)
        return m.x, -15.0
    raise KeyError(id)


# ---- The elements ----

def powers(id, rng):
    m = Mix(6.0)
    cut = lambda n, s=1.0, d=0.08, f=0: fade(hp(speed(trim(rec(n)), s), f) if f else speed(trim(rec(n)), s), 0.0005, 0.01, d)
    if id == "thread": return m.add(NOTES(107, 55, 110, 0.8, 1.2)).add(NOTES(107, 62, 100, 0.8, 1.2), 0.07, -2).add(air(0.4, 1500, rng, 0.4, 0.25, 0.2), 0.02, -9).x, -13.0
    if id == "unbind": return m.add(NOTES(106, 67, 122, 0.1, 0.5)).add(rec("perc_snap2"), 0.0, -2).add(cloth(0.2, rng, 2), 0.02, -9).x, -13.0
    if id == "dawn":
        for i, k in enumerate((72, 76, 79, 84)): m.add(NOTES(14, k, 90, 1.6, 2.4), 0.08 * i, -2 * i)
        return room(m.add(air(1.2, 1200, rng, 0.4, 0.3, 0.3), 0.0, -9).x, 1.8, -14, rng), -12.5
    if id == "lens":
        return room(m.add(speed(rec("perc_bell2"), 1.9)[:int(1.6 * R)]).add(speed(rec("perc_bell2"), 2.85)[:int(1.6 * R)], 0.1, -4).x, 1.6, -15, rng), -14.0
    if id == "mark" or id == "reveal":
        for i, k in enumerate((89, 84) if id == "mark" else (81, 86, 93)): m.add(NOTES(11, k, 80, 0.6, 1.4), 0.12 * i, -2 * i)
        if id == "reveal": m.add(air(1.0, 2600, rng, 0.45, 0.3, 0.1), 0.0, -11)
        return room(m.x, 1.2, -17, rng), -15.5
    if id == "heal":
        m.add(cut("default_chest_open", 1.5, 0.1, 500), 0.0, -12).add(drop(rng, 0.08, 400, 4000), 0.08, -13)
        for i, k in enumerate((62, 66, 69, 74)): m.add(NOTES(107, k, 78, 1.0, 1.8), 0.32 + 0.11 * i, -1)
        return room(m.x, 1.4, -16, rng), -14.0
    raise KeyError(id)


# ---- Pages and news: wood, paper, strings ----

def news(id, rng):
    m = Mix(9.0)
    tap = lambda k, d=0.03: fade(lp(speed(trim(rec("default_dig_choppy.2")), k), 2600), 0.001, 0.0, d)
    seq = lambda prog, keys, gap, v=84, ln=1.4: [m.add(NOTES(prog, k, v, ln, ln + 1.2), gap * i, -0.6 * i) for i, k in enumerate(keys)]
    if id == "ui_move": return m.add(tap(1.5, 0.014)).x, -25.0
    if id == "ui_ok": return m.add(tap(1.1, 0.03)).add(NOTES(107, 74, 60, 0.3, 0.8), 0.01, -11).x, -19.0
    if id == "ui_back": return m.add(tap(0.8, 0.03)).add(fade(hp(sand(rng, (1.2, 1.4), 6000), 900), 0.01, 0.03, 0.04), 0.01, -12).x, -20.0
    if id == "deny": return m.add(tap(0.75, 0.04)).add(tap(0.62, 0.05), 0.10, -1).x, -17.0
    if id == "note": m.add(fade(hp(speed(rec("default_dig_snappy"), 0.9), 900), 0.01, 0.08, 0.08), 0.0, -9); seq(107, (69, 74), 0.13, 78); return room(m.x, 1.2, -18, rng), -15.5
    if id == "skill": seq(107, (62, 69, 74, 81), 0.12, 88); m.add(speed(rec("perc_bell2"), 0.75), 0.36, -10); return room(m.x, 2.0, -15, rng), -14.0
    if id == "level": seq(107, (50, 57, 62, 69, 74), 0.12, 96); m.add(NOTES(116, 43, 110, 1.0, 2.2), 0.6, -4).add(speed(rec("perc_bell"), 0.8), 0.6, -9); return room(m.x, 2.2, -15, rng), -13.0
    if id == "quest": m.add(NOTES(77, 74, 92, 0.42, 1.0), 0.0).add(NOTES(77, 81, 92, 1.4, 2.4), 0.48).add(NOTES(107, 50, 90, 2.0, 3.0), 0.48, -4).add(NOTES(107, 57, 84, 2.0, 3.0), 0.55, -6); return room(m.x, 2.2, -15, rng), -14.0
    if id == "doubt": return m.add(NOTES(106, 57, 92, 0.25, 0.6)).add(NOTES(106, 63, 88, 0.4, 0.8), 0.18, -1).x, -15.0
    if id == "spotted": return room(m.add(NOTES(116, 50, 122, 0.3, 0.8)).add(NOTES(116, 55, 122, 0.3, 0.8), 0.09, 0).add(NOTES(106, 69, 122, 0.5, 1.0), 0.17, -1).add(tap(0.7, 0.05), 0.17, -5).x, 0.6, -21, rng), -11.0
    if id == "lost": return room(m.add(NOTES(77, 64, 78, 0.5, 1.0)).add(NOTES(77, 59, 74, 0.8, 1.6), 0.5, -2).x, 1.3, -16, rng), -16.0
    if id == "found": return m.add(NOTES(106, 45, 112, 0.6, 1.0)).add(NOTES(116, 41, 108, 0.6, 1.2), 0.0, -3).x, -13.5
    raise KeyError(id)


# ---- Voices without words: breath, animals, people far away ----

def throat(pitch, rng, wobble=0.012, rough=0.0, tilt=1.0):
    """A larynx: one puff of air per turn, never two alike. `pitch` is a curve in hertz, one value per sample."""
    n = len(pitch)
    shake = 1 + wobble * lp(rng.standard_normal(n), 9, 1) / 0.02 * 0.5
    f = pitch * np.clip(shake, 0.8, 1.2)
    if rough:
        f = f * (1 + rough * 0.25 * np.sign(np.sin(np.cumsum(2 * np.pi * f / 2) / R)))     # every second turn is late
    ph = np.cumsum(f) / R % 1.0
    open_ = 0.62
    puff = np.where(ph < open_, np.sin(np.pi * ph / open_) ** 2 * (1 - 0.35 * ph), 0.0)
    x = np.diff(puff, prepend=0.0) * 40
    air_ = rng.standard_normal(n) * (0.25 + puff) * 0.16
    return lp(x, 5200 / tilt, 1) + air_


def mouth(x, forms, width=(0.10, 0.09, 0.09, 0.10), gain=(1.0, 0.7, 0.35, 0.2)):
    """The resonances of a throat and a mouth over a source."""
    y = np.zeros(len(x))
    for f, w, g in zip(forms, width, gain):
        b, a = signal_peak(f, w)
        y += g * lfilter(b, a, x)
    return y


def curve(points, seconds):
    """A line through (share of the time, value), rounded."""
    n = int(seconds * R)
    t = np.linspace(0, 1, n)
    y = np.interp(t, [p[0] for p in points], [p[1] for p in points])
    k = max(3, int(0.03 * R)) | 1
    return np.convolve(np.pad(y, k // 2, "edge"), np.hanning(k) / np.hanning(k).sum(), "valid")[:n]


def sigh(seconds, a, b, rng, forms, sharp=0.3):
    """Air through an open mouth."""
    n = int(seconds * R)
    e = curve([(0, 0), (sharp, 1), (0.6, 0.75), (1, 0)], seconds)
    x = bp(rng.standard_normal(n), a, b, 1)
    return (0.5 * x / x.std() + mouth(x / x.std(), forms, (0.25, 0.22, 0.2, 0.2))) * e ** 1.5


def lips(seconds, rate, rng, low=300, high=2600):
    """A horse blows through loose lips: they flap, slower and slower."""
    n = int(seconds * R)
    ph = np.cumsum(curve([(0, rate), (1, rate * 0.62)], seconds) * (1 + 0.05 * lp(rng.standard_normal(n), 14, 1) / 0.03)) / R
    flap = np.clip(np.sin(2 * np.pi * ph), 0, 1) ** 1.5
    x = bp(rng.standard_normal(n), low, high, 1)
    return x * (0.22 + flap) * curve([(0, 0), (0.05, 1), (0.5, 0.6), (1, 0)], seconds)


def voices(id, rng):
    # Real animals, each in its own voice: two horses, a stag in the rut, a wolf, a ram and something large that growls.
    real = {"call_sable": ("322445", 0.97, -13), "call_flint": ("321950", 0.9, -14), "call_bracken": ("169540", 0.95, -14), "call_rill": ("399186", 1.0, -15),
            "call_slate": ("365408", 0.72, -15), "call_veil": ("338674", 1.25, -17), "howl": ("399186", 0.86, -15), "snort": ("392307", 1.0, -17), "breath": ("275388", 0.95, -20)}
    if id in real:
        who, k, level = real[id]
        return speed(rec("beast_" + who), k), float(level)
    m = Mix(9.0)
    if id == "breath":
        m.add(sigh(0.36, 350, 1900, rng, (620, 1300, 2300)), 0.0, -3).add(sigh(0.40, 250, 1400, rng, (480, 1000, 2000), 0.2), 0.34, 0); return m.x, -15.0
    if id == "pant":
        m.add(sigh(0.20, 700, 3200, rng, (900, 1900, 2900)), 0.0, -2).add(sigh(0.24, 500, 2400, rng, (700, 1500, 2500), 0.2), 0.22, 0); return m.x, -16.0
    if id == "snort":
        m.add(lips(0.85, 25, rng)).add(sigh(0.5, 300, 1500, rng, (520, 1100, 2100), 0.08), 0.0, -4).add(sand(rng, (0.5, 0.6), 700), 0.0, -14); return room(m.x, 0.4, -26, rng), -13.0
    if id == "chuff":
        for i in range(4): m.add(mouth(throat(curve([(0, 74), (1, 60)], 0.10), rng, 0.03, 0.3), (330, 720, 1500)) * np.hanning(int(0.10 * R)), 0.105 * i, -1.5 * i).add(sigh(0.09, 250, 1300, rng, (450, 900, 1700)), 0.105 * i, -3 - 1.5 * i)
        return m.x, -15.0
    if id.startswith("call_"):
        who = id[5:]
        # Pitch over time, resonances, seconds, roughness, how much of it is breath.
        d = {"sable": ([(0, 520), (0.08, 980), (0.25, 1150), (0.55, 860), (0.8, 560), (1, 300)], (900, 1750, 2900, 4100), 1.45, 0.5, -11),
             "bracken": ([(0, 96), (0.15, 150), (0.6, 140), (1, 88)], (360, 820, 1700, 2600), 1.35, 0.45, -9),
             "rill": ([(0, 290), (0.12, 560), (0.3, 610), (0.8, 585), (1, 360)], (560, 1120, 2300, 3300), 2.5, 0.0, -18),
             "flint": ([(0, 262), (0.5, 235), (1, 190)], (620, 1450, 2500, 3500), 1.05, 0.25, -10),
             "slate": ([(0, 196), (0.15, 246), (0.7, 232), (1, 180)], (720, 1650, 2700, 3700), 0.95, 0.35, -12),
             "veil": ([(0, 430), (0.2, 640), (0.7, 520), (1, 300)], (980, 2100, 3300, 4300), 0.75, 0.6, -6)}[who]
        pitch, forms, n, rough, hush = d
        x = mouth(throat(curve(pitch, n), rng, 0.02, rough), forms)
        t = np.arange(len(x)) / R
        if who in ("sable", "flint", "slate"):                 # whinny, nicker, bleat: the voice flutters
            k = {"sable": 12.0, "flint": 13.0, "slate": 9.5}[who]
            x *= np.clip(0.55 + 0.6 * np.sin(2 * np.pi * np.cumsum(curve([(0, k * 1.15), (1, k * 0.85)], n)[:len(t)]) / R), 0.04, 1.2) ** (1.0 if who == "sable" else 1.6)
        x *= curve([(0, 0), (0.06, 1), (0.65, 0.8), (1, 0)], n)[:len(x)]
        m.add(x).add(sigh(n, forms[0] * 0.7, forms[2], rng, forms[:3], 0.15), 0.0, hush)
        if who == "sable": m.add(lips(0.5, 23, rng), 1.35, -9)
        if who == "bracken": m.add(mouth(throat(curve([(0, 118), (0.3, 142), (1, 86)], 0.6), rng, 0.03, 0.5), forms) * np.hanning(int(0.6 * R)), 1.45, -3)
        if who == "veil": m.add(mouth(throat(curve([(0, 520), (0.3, 600), (1, 260)], 0.5), rng, 0.03, 0.8), forms) * np.hanning(int(0.5 * R)), 0.55, -4)
        return room(m.x, 1.8 if who == "rill" else 0.7, -17 if who == "rill" else -22, rng, 4200), -11.0
    if id == "howl":
        x = mouth(throat(curve([(0, 270), (0.14, 505), (0.25, 540), (0.7, 520), (0.9, 430), (1, 300)], 2.9), rng, 0.012), (520, 1040, 2100, 3000), gain=(1.0, 0.45, 0.12, 0.06)) * curve([(0, 0), (0.12, 1), (0.75, 0.8), (1, 0)], 2.9)
        y = mouth(throat(curve([(0, 330), (0.2, 610), (0.7, 580), (1, 390)], 2.0), rng, 0.015), (600, 1200, 2300, 3100), gain=(1.0, 0.45, 0.12, 0.06)) * curve([(0, 0), (0.2, 1), (0.7, 0.7), (1, 0)], 2.0)
        m.add(x).add(y, 1.1, -7)
        return lp(room(m.x, 3.0, -8, rng, 2400), 3400, 1)[:int(5.0 * R)], -12.0
    if id == "meow":
        x = throat(curve([(0, 480), (0.25, 690), (0.6, 640), (1, 430)], 0.7), rng, 0.01)
        a = mouth(x, (700, 1900, 3100, 4300)); b = mouth(x, (1050, 1500, 2900, 4100)); k = curve([(0, 0), (0.45, 1), (1, 0.2)], 0.7)[:len(x)]
        m.add((a * (1 - k) + b * k) * curve([(0, 0), (0.12, 0.7), (0.5, 1), (1, 0)], 0.7)[:len(x)]); return m.x, -14.5
    if id == "talk":
        for i, (f, w) in enumerate((((520, 1450, 2500, 3400), 0.15), ((680, 1150, 2450, 3400), 0.17), ((380, 1900, 2550, 3400), 0.13))):
            m.add(mouth(throat(curve([(0, 128 - 6 * i), (0.4, 136 - 8 * i), (1, 112 - 6 * i)], w), rng, 0.02), f) * np.hanning(int(w * R)) ** 0.6, 0.15 * i, -1.5 * i)
        return lp(m.x, 2600, 1), -19.0
    if id in ("humming", "song"):
        tune = [(0.0, 294, .62), (.6, 349, .62), (1.2, 330, .62), (1.8, 262, .62), (2.4, 294, 1.2)] if id == "humming" else [(0.05, 220, .9), (.85, 261.6, .8), (1.55, 293.7, 1.5), (2.9, 261.6, .85), (3.65, 220, .85), (4.4, 196, .9), (5.15, 220, 2.0)]
        for i, (t, f, n) in enumerate(tune):
            for part, (k, g) in enumerate(((1.0, 0), (0.5, -5)) if id == "song" and i > 1 else ((1.0, 0),)):
                n1 = n + 0.12
                vib = 1 + 0.008 * np.sin(2 * np.pi * 5.2 * np.arange(int(n1 * R)) / R) * np.linspace(0, 1, int(n1 * R))
                x = throat(curve([(0, f * k * 0.96), (0.08, f * k), (1, f * k)], n1) * vib, rng, 0.006, 0.0, 1.8)
                shut = id == "humming"
                m.add(mouth(x, (290, 1050, 2200) if shut else (520, 1000, 2500), gain=(1.0, 0.12, 0.04) if shut else (1.0, 0.5, 0.15)) * curve([(0, 0), (0.12, 1), (0.8, 0.85), (1, 0)], n1), t + 0.05 * part, g)
        return room(m.x, 2.4, -12, rng, 2600)[:int(8.6 * R)], -14.0
    if id == "whistle":
        n = 0.86
        f = curve([(0, 1500), (0.22, 2250), (0.27, 2300), (0.34, 2280), (0.7, 1900), (1, 1580)], n)
        e = curve([(0, 0), (0.05, 1), (0.22, 0.9), (0.265, 0.08), (0.31, 1), (0.8, 0.8), (1, 0)], n)
        ph = 2 * np.pi * np.cumsum(f * (1 + 0.004 * lp(rng.standard_normal(len(f)), 12, 1) / 0.03)) / R
        hiss = rng.standard_normal(len(f))
        breath_ = lp(hiss, 220, 1) * np.sin(ph) / 0.05                     # air that takes the whistle's pitch
        m.add((np.sin(ph) + 0.05 * np.sin(2 * ph) + 0.25 * breath_ + 0.05 * hiss) * e)
        return room(m.x, 1.6, -17, rng, 5200), -11.5
    if id == "birds":
        # A flock goes up: wings, and one or two that complain.
        for b in range(6):
            t, gap = 0.10 * b * rng.uniform(0.5, 1.4), rng.uniform(0.070, 0.10)
            for i in range(14):
                w = fade(bp(noise(0.05, rng), 350, 2600, 1), 0.012, 0.006, 0.012)
                m.add(w, t + gap * i * (1 + 0.012 * i), -3 - 1.3 * i + rng.uniform(-3, 2)).add(cloth(0.05, rng, 1), t + gap * i, -14 - 1.3 * i)
        for i in range(2): m.add(speed(rec("misc_crow"), rng.uniform(1.0, 1.15))[:int(0.6 * R)], 0.3 + 0.55 * i, -10 - 4 * i)
        return room(m.x, 1.0, -20, rng, 4000), -14.0
    raise KeyError(id)


NOTES = None        # set by build.py: one note of a recorded instrument, mono


def table():
    """Every sound that has a recipe: its name, how it is made, and how long it may last."""
    t = {}
    for f in ("tile", "wood", "stone", "leaf", "ash", "snow", "water", "wire", "wet", "mud", "sand", "grit", "root", "salt", "silt", "grass"):
        for i, c in enumerate(TAKES):
            t["step_%s_%s" % (f, c)] = (lambda rng, f=f, i=i: step(f, i, rng), SLOT)
    for f in ("", "soft", "wet", "wood", "sand", "snow", "mud"):
        for i, c in enumerate(TAKES):
            t["hoof_%s%s" % (f + "_" if f else "", c)] = (lambda rng, f=f, i=i: hoof(f, i, rng), SLOT)
    for i, c in enumerate(TAKES):
        t["paw_" + c] = (lambda rng, i=i: paw(False, i, rng), 0.5)
        t["paw_hard_" + c] = (lambda rng, i=i: paw(True, i, rng), 0.5)
    for ids, make, longest in (
            ("echo echo_hit awaken awaken_end art fear rewind", fights, 9.0),
            ("cue_none cue_elbow cue_taps cue_crouch cue_chant cue_flash cue_fan", cues, 2.4),
            ("powder ball ram dry gather herd gallop harness", arms, 4.5),
            ("thread unbind dawn lens mark reveal heal", powers, 7.0),
            ("breath pant snort chuff howl meow talk humming song whistle birds call_sable call_bracken call_rill call_flint call_slate call_veil", voices, 9.0),
            ("ui_move ui_ok ui_back deny note skill level quest doubt spotted lost found", news, 9.0)):
        for id in ids.split():
            t[id] = (lambda rng, id=id, make=make: make(id, rng), longest)
    t.update(blows.table(blows.BOOK))
    t.update(blows.table(deeds.BOOK))
    return t
