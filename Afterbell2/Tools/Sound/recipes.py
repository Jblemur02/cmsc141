"""What every sound is made of. A recipe returns samples and the level (loudest moment, in decibels) it is brought to."""
import numpy as np

from scipy.signal import iirpeak, lfilter

from kit import *

def signal_peak(f, width):
    return iirpeak(min(f, R * 0.45), 1.0 / width, fs=R)


TAKES = "abcdefgh"
STEP = -17.0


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


def twigs(rng, decay=0.05):
    x = rec("default_dig_snappy")
    a = int(rng.integers(0, len(x) // 2))
    return fade(speed(x[a:], rng.uniform(0.7, 1.15)), 0.003, 0.02, decay, 0.2)


def gravel(rng, k=(0.8, 1.1)):
    return speed(trim(rec(["default_gravel_dig.1", "default_gravel_dig.2", "default_gravel_dug.1", "default_gravel_dug.2", "default_gravel_dug.3"][int(rng.integers(5))])), rng.uniform(*k))


def plank(x, rng, f=104.0, dry=0.25):
    j = f * rng.uniform(0.9, 1.12)
    return through(x, [j, j * 1.74, j * 2.9, j * 4.4, j * 7.1], [0.052, 0.040, 0.026, 0.016, 0.009], rng, dry)


def chop(rng, k=(0.8, 1.1), top=2400):
    return lp(speed(trim(rec(pick(rng, "default_dig_choppy", 3))), rng.uniform(*k)), top)


def splash(rng, k=1.0, top=9000):
    return lp(speed(trim(rec("watersplash2"), 0.05), k), top)


# ---- Feet ----

def step(floor, rng):
    m = Mix(0.62)
    gap, toe = rng.uniform(0.055, 0.090), rng.uniform(-9, -5)
    twice = [(0.004, 0.0), (0.004 + gap, toe)]
    weight = -15.0
    if floor in ("stone", "wet", "tile"):
        for t, g in twice:
            m.add(sole(rng, (1.0, 1.18) if floor == "tile" else (0.70, 0.90), 3600 if floor == "tile" else 2300 if floor == "wet" else 2700), t, g)
            m.add(fade(bp(gravel(rng), 1500, 5200), 0.004, 0.0, 0.028, 0.12), t + 0.004, g - 17)
        if floor == "tile":
            j = rng.uniform(0.88, 1.14)
            m.add(modes([1130 * j, 1910 * j, 3080 * j], [1, 0.7, 0.4], [0.016, 0.012, 0.007], 0.1, rng), 0.004, -15).add(sole(rng, (1.1, 1.3), 3200), 0.004 + rng.uniform(0.025, 0.04), -15)
        if floor == "wet":
            m.add(drop(rng, 0.045), 0.006, -9).add(drop(rng, 0.03, 1400, 7000), 0.004 + gap, -15)
        x = room(m.x, 0.38, -25, rng, 3600)
    elif floor in ("wood", "root"):
        for t, g in twice:
            m.add(hp(plank(sole(rng, (0.7, 0.9), 2200), rng, 150 if floor == "wood" else 170, 0.9), 110), t, g)
            m.add(chop(rng, (0.6, 0.8), 1500), t, g - 5)
        if floor == "root":
            m.add(twigs(rng, 0.03), 0.01, -17).add(sand(rng, (0.7, 0.9), 1500), 0.0, -8)
        x = room(m.x, 0.25, -28, rng, 2600)
    elif floor == "leaf":
        for t, g in twice:
            m.add(fade(sand(rng, (0.75, 1.0), 2600), 0.004, 0.03, 0.05), t, g - 2).add(twigs(rng), t + 0.006, g - 9)
        x = m.x
    elif floor == "ash":
        m.add(sand(rng, (0.62, 0.8), 1700)).add(fade(hp(sand(rng, (0.9, 1.2), 7000), 1800), 0.01, 0.04, 0.05), 0.02, -14).add(lp(speed(rec(pick(rng, "default_snow_footstep", 5)), 0.9), 1200), 0.0, -9)
        x = m.x
    elif floor in ("snow", "salt"):
        m.add(speed(rec(pick(rng, "default_snow_footstep", 5)), rng.uniform(0.9, 1.15) * (1.0 if floor == "snow" else 1.35)))
        m.add(fade(bp(sand(rng, (0.9, 1.2), 7000), 900, 5200), 0.01, 0.05, 0.06), 0.03, -10)
        if floor == "salt":
            m.add(fade(hp(gravel(rng, (1.0, 1.3)), 1500), 0.002, 0.03, 0.04), 0.02, -9).add(fade(speed(rec(pick(rng, "default_ice_dig", 3)), 0.9), 0.001, 0.0, 0.02), 0.03, -14)
        x, weight = lp(m.x, 6500), -17
    elif floor == "water":
        m.add(drop(rng, 0.16, 260, 6500, (0.8, 1.1))).add(drop(rng, 0.10, 900, 7500, (1.0, 1.3)), gap + 0.03, -8)
        x = m.x
    elif floor == "wire":
        m.add(hp(speed(trim(rec(pick(rng, "default_metal_footstep", 3))), rng.uniform(1.25, 1.5)), 420)).add(blade(520 * rng.uniform(0.92, 1.1), 0.09, 0.4, rng, 0.4), 0.0, -14)
        x, weight = m.x, -19
    elif floor in ("mud", "silt"):
        for t, g in twice:
            m.add(fade(sand(rng, (0.5, 0.66), 1000 if floor == "mud" else 1500), 0.006, 0.04, 0.06), t, g).add(lp(drop(rng, 0.09, 180, 2600, (0.5, 0.7)), 1500), t + 0.01, g - (3 if floor == "mud" else 8))
        x = m.x
    elif floor == "sand":
        m.add(sand(rng, (0.8, 1.05), 3800)).add(fade(sand(rng, (0.9, 1.15), 3000), 0.01), gap, toe - 2)
        x, weight = m.x, -16
    else:  # grit
        m.add(fade(lp(gravel(rng, (0.7, 0.95)), 5200), 0.002, 0.03, 0.05)).add(sole(rng, (0.7, 0.85), 2000), 0.0, -5).add(fade(lp(gravel(rng), 4600), 0.004, 0.02, 0.04), gap, toe - 3)
        x = room(m.x, 0.3, -26, rng, 3400)
    o = Mix(len(x) / R).add(x).add(lp(thud(rng.uniform(66, 84), 0.028, rng), 240), 0.004, weight).add(cloth(0.26, rng, 2), 0.0, -33)
    return o.x, STEP


# The hollow of a hoof, the shoe under it, and half a tonne above.
def hoof(floor, rng):
    m = Mix(0.62)
    j = rng.uniform(0.92, 1.09)
    if floor in ("", "wet", "wood"):
        knock = sole(rng, (0.6, 0.76), 3000)
        m.add(through(knock, [590 * j, 1010 * j, 1620 * j, 2350 * j], [0.017, 0.012, 0.007, 0.004], rng, 0.5)).add(fade(hp(speed(rec("default_dig_metal"), 1.2), 2600), 0.001, 0.0, 0.018, 0.1), 0.0, -21)
        if floor == "wood":
            m.add(plank(knock, rng, 88, 0.1), 0.0, 1)
        if floor == "wet":
            m.add(drop(rng, 0.07), 0.008, -7)
        x = room(m.x, 0.42, -24, rng, 3400)
    elif floor == "soft":
        x = m.add(sand(rng, (0.5, 0.62), 900)).add(twigs(rng, 0.03), 0.01, -20).x
    elif floor == "sand":
        x = m.add(sand(rng, (0.55, 0.72), 2200)).x
    elif floor == "snow":
        x = m.add(speed(rec(pick(rng, "default_snow_footstep", 5)), rng.uniform(0.66, 0.8))).add(sand(rng, (0.6, 0.7), 2400), 0.02, -8).x
    else:
        x = m.add(sand(rng, (0.45, 0.55), 900)).add(lp(drop(rng, 0.12, 160, 3000, (0.5, 0.65)), 1900), 0.012, -2).x
    return Mix(len(x) / R).add(x).add(thud(rng.uniform(62, 74), 0.045, rng), 0.002, -13 if floor in ("", "wet", "wood") else -7).x, -13.0


def paw(hard, rng):
    m = Mix(0.4).add(lp(sand(rng, (0.6, 0.75), 1100), 800)).add(thud(rng.uniform(74, 92), 0.026, rng), 0.0, -4)
    if hard:
        m.add(hp(sole(rng, (1.5, 1.9), 5200), 1500), 0.0, -14).add(hp(sole(rng, (1.6, 2.0), 5200), 1700), 0.018, -18)
    return m.x, -19.0


def moves(rng, id):
    m = Mix(1.4)
    stone = lambda k=(0.62, 0.8): sole(rng, k, 2300)
    if id == "jump":
        m.add(stone(), 0.0, -4).add(fade(sand(rng, (0.9, 1.1), 3000), 0.004, 0.02, 0.04), 0.0, -8).add(cloth(0.34, rng, 3), 0.03, -9).add(air(0.3, 420, rng, 0.4, 0.3), 0.02, -13); lv = -15.0
    elif id == "land":
        m.add(stone()).add(stone(), 0.028, -3).add(thud(74, 0.05, rng), 0.0, -2).add(cloth(0.3, rng, 2), 0.03, -14).add(drop(rng, 0.05), 0.01, -13); lv = -12.5
    elif id == "land_hard":
        m.add(stone((0.5, 0.62))).add(stone(), 0.03, -2).add(thud(58, 0.10, rng), 0.0, 1).add(rec("perc_impact1"), 0.0, -6).add(gravel(rng), 0.02, -12).add(cloth(0.5, rng, 4), 0.04, -12); lv = -10.0
    elif id in ("roll", "roll_perfect", "dodge_roll"):
        m.add(cloth(0.62, rng, 6), 0.0, -5).add(thud(80, 0.04, rng), 0.09, -5).add(lp(sand(rng, (0.6, 0.7), 1500), 1300), 0.09, -6).add(thud(68, 0.05, rng), 0.24, -3).add(sand(rng, (0.6, 0.75), 1800), 0.25, -7)
        m.add(stone(), 0.45, -4).add(stone(), 0.52, -8).add(air(0.55, 300, rng, 0.4, 0.35), 0.0, -12); lv = -13.5
        if id == "roll_perfect":
            m.add(air(0.5, 900, rng, 0.45, 0.25), 0.05, -9).add(blade(1240, 0.5, 0.9, rng, 0.4), 0.5, -24); lv = -13.0
    elif id == "vault":
        m.add(lp(rec("perc_snap2"), 1500), 0.0, -3).add(sand(rng, (0.8, 1.0), 2600), 0.01, -8).add(cloth(0.4, rng, 4), 0.05, -7).add(air(0.3, 420, rng), 0.08, -14); lv = -14.5
    elif id == "grab":
        m.add(lp(rec("perc_snap2"), 1700)).add(sole(rng, (0.9, 1.1), 1800), 0.0, -4).add(cloth(0.2, rng, 2), 0.03, -12); lv = -14.5
    elif id == "kick":
        m.add(stone((0.55, 0.7))).add(thud(82, 0.045, rng), 0.0, -3).add(cloth(0.3, rng, 3), 0.02, -10).add(air(0.26, 620, rng), 0.02, -12); lv = -13.0
    elif id == "slide":
        m.add(grains(["default_sand_footstep.1", "default_sand_footstep.2", "default_sand_footstep.3", "default_gravel_dig.2"], 0.7, 70, rng, lambda t: 1 - 0.6 * t, 0.7, 1.1), 0.0).add(cloth(0.6, rng, 4), 0.0, -14).add(thud(70, 0.05, rng), 0.0, -9); lv = -14.0
    elif id == "dash":
        m.add(air(0.42, 760, rng, 0.35, 0.26, 0.5)).add(cloth(0.36, rng, 3), 0.0, -9).add(stone(), 0.0, -9).add(rec("perc_swash"), 0.02, -16); lv = -13.0
    elif id == "dodged":
        m.add(air(0.36, 900, rng, 0.35, 0.22, 0.4)).add(cloth(0.34, rng, 3), 0.0, -7).add(stone(), 0.03, -11); lv = -13.5
    elif id == "dodge_perfect":
        x = rec("perc_swoosh")
        m = Mix(2.2).add(fade(x[::-1], 0.05, 0.4, 0.1), 0.0, -8).add(air(0.4, 1500, rng, 0.4, 0.18, 0.3), 0.0, -2).add(lp(speed(rec("ambi_dark_woosh")[int(0.7 * R):], 1.3), 1400), 0.10, -5).add(thud(46, 0.32, rng), 0.12, -4).add(blade(1660, 0.9, 1.6, rng, 0.35), 0.10, -21)
        return room(m.x, 1.4, -17, rng), -11.0
    elif id == "cloud":
        m.add(air(1.0, 520, rng, 0.4, 0.32, 0.6)).add(lp(rec("ambi_swoosh")[int(0.5 * R):], 2400), 0.0, -8); lv = -14.0
    elif id == "hook":
        m.add(air(0.42, 2100, rng, 0.45, 0.3, 0.1)).add(fade(speed(rec("default_dig_metal"), 1.25), 0.001, 0.0, 0.05), 0.40, -3).add(blade(1700, 0.12, 0.3, rng), 0.40, -10); lv = -13.5
    elif id == "splash":
        m = Mix(1.6).add(splash(rng)).add(thud(90, 0.08, rng), 0.0, -8).add(drop(rng, 0.2, 200, 5000), 0.18, -10); lv = -12.0
    elif id == "grip_low":
        m.add(grains(["default_sand_footstep.2", "default_dig_choppy.2"], 0.45, 14, rng, None, 0.6, 0.9, 0.08), 0.0).add(cloth(0.4, rng, 3), 0.0, -8); lv = -15.5
    elif id == "slip":
        m.add(grains(["default_gravel_dig.1", "default_sand_footstep.1", "default_gravel_dug.2"], 0.45, 60, rng, lambda t: 1 - 0.7 * t, 0.7, 1.1, 0.08)).add(cloth(0.35, rng, 3), 0.0, -9).add(stone(), 0.02, -6); lv = -13.5
    elif id == "mount":
        m.add(cloth(0.5, rng, 4)).add(speed(rec("doors_door_open"), 0.8), 0.1, -13).add(thud(72, 0.06, rng), 0.3, -3).add(fade(hp(speed(rec("default_dig_metal"), 1.5), 2400), 0.001, 0, 0.03), 0.34, -20); lv = -13.5
    elif id == "takedown":
        m.add(cloth(0.35, rng, 4)).add(rec("player_damage"), 0.10, 0).add(cloth(0.5, rng, 3), 0.32, -7).add(thud(62, 0.09, rng), 0.52, 0).add(lp(sand(rng, (0.6, 0.7), 1200), 1000), 0.53, -5); lv = -13.5
    elif id == "toss":
        m.add(air(0.3, 780, rng, 0.35, 0.25)).add(cloth(0.2, rng, 2), 0.0, -8); lv = -16.5
    return m.x, lv


# ---- Blades and blows ----

def swing(id, rng):
    if id == "swing_light":
        x = Mix(0.4).add(air(0.27, 2300, rng, 0.48, 0.19, 0.30)).add(bp(rec("perc_swoosh"), 500, 9000), 0.0, -7).x
        return x, -14.5
    if id == "swing_heavy":
        return Mix(0.6).add(air(0.44, 1050, rng, 0.52, 0.20, 0.55)).add(speed(rec("perc_swoosh"), 0.72), 0.02, -9).add(cloth(0.35, rng, 2), 0.0, -17).x, -13.0
    return Mix(0.95).add(air(0.74, 480, rng, 0.52, 0.22, 0.8)).add(lp(speed(rec("ambi_swoosh")[int(0.62 * R):], 1.6), 1600), 0.0, -6).add(cloth(0.5, rng, 3), 0.0, -18).x, -12.0


def flesh(rng, big):
    """What every blow has in common: weight on a padded body."""
    m = Mix(0.9).add(lp(speed(rec("player_damage"), rng.uniform(0.85, 1.05) * (0.8 if big else 1.0)), 2200)).add(thud(72 if big else 96, 0.10 if big else 0.05, rng), 0.0, 0 if big else -4).add(cloth(0.22, rng, 2), 0.0, -14)
    return m.x


def cutting(rng, big):
    """An edge through cloth and leather."""
    m = Mix(0.5).add(fade(bp(sand(rng, (1.2, 1.5), 9000), 1300, 7800), 0.001, 0.02, 0.06 if big else 0.035)).add(fade(bp(rec("default_dig_snappy")[int(0.11 * R):], 1500, 8000), 0.001, 0.01, 0.04), 0.004, -9)
    return m.x


def struck(kind, rng, big):
    """The voice of the weapon itself."""
    k = 0.84 if big else 1.0
    L = 2.2 if big else 1.0
    m = Mix(2.0)
    ping = lambda n, s, d, f=0: fade(hp(speed(trim(rec(n)), s), f) if f else speed(trim(rec(n)), s), 0.0005, 0.01, d)
    if kind == "steel":
        m.add(ping("default_dig_metal", 1.15 * k, 0.05, 900)).add(cutting(rng, big), 0.0, -2).add(blade(1240 * k, 0.12 * L, 1.4, rng), 0.0, -15)
    elif kind == "bronze":
        m.add(ping("default_place_node_metal.1", 0.72 * k, 0.09, 200)).add(modes([408 * k, 486 * k, 612 * k, 820 * k, 1120 * k, 1690 * k], [1, .7, .4, .6, .3, .2], np.array([.34, .30, .22, .2, .12, .07]) * L, 1.8, rng), 0.0, -10)
    elif kind == "wire":
        m.add(lp(rec("perc_snap"), 7000)).add(cutting(rng, big), 0.002, -3).add(blade(2300 * k, 0.09 * L, 0.8, rng, 0.4), 0.0, -17)
    elif kind == "wood":
        m.add(chop(rng, (0.8 * k, 1.0 * k), 3600)).add(plank(sole(rng, (0.8, 1.0), 2600), rng, 210 * k, 0.2), 0.0, -3)
    elif kind == "wind":
        m.add(air(0.30, 1500 * k, rng, 0.25, 0.20, 0.8)).add(rec("perc_swash"), 0.0, -7).add(cutting(rng, big), 0.01, -8)
    elif kind == "porcelain":
        m.add(ping("default_break_glass.1", 0.80 * k, 0.07 * L, 500)).add(ping("default_dig_cracky.2", 1.2 * k, 0.03), 0.0, -2).add(modes(np.array([1480, 2310, 3720, 5200]) * k, [1, .7, .5, .3], np.array([.05, .06, .04, .03]) * L, 0.6, rng), 0.0, -11)
    elif kind == "iron":
        m.add(ping("doors_steel_door_close", 0.85 * k, 0.10 * L)).add(ping("default_dug_metal.2", 0.9 * k, 0.12), 0.0, -2).add(modes(np.array([236, 361, 540, 905]) * k, [1, .6, .5, .3], np.array([.16, .13, .09, .05]) * L, 1.2, rng), 0.0, -13)
    elif kind == "stone":
        m.add(ping("default_dig_cracky.1", 0.62 * k, 0.05)).add(ping("default_dig_cracky.3", 0.7 * k, 0.05), 0.012, -4).add(fade(gravel(rng, (0.7, 0.9)), 0.002, 0.03, 0.10 * L), 0.02, -10)
    elif kind == "glass":
        m.add(ping("default_break_glass.3", 0.9 * k, 0.12 * L, 400)).add(ping("default_break_glass.2", 0.8 * k, 0.10 * L, 1500), 0.012, -8)
    elif kind == "ice":
        m.add(ping(pick(rng, "default_ice_dig", 3), 0.85 * k, 0.06)).add(ping("default_ice_dug", 0.9 * k, 0.09 * L), 0.0, -3).add(ping("default_break_glass.3", 1.25 * k, 0.06 * L, 2000), 0.02, -13)
    elif kind == "string":
        m.add(NOTES(106, 50 if big else 55, 118, 0.5, 1.0), 0.0).add(cutting(rng, big), 0.0, -6)
    elif kind == "water":
        m.add(splash(rng, 0.9 * k)).add(drop(rng, 0.12, 200, 5000), 0.02, -5)
    elif kind == "sap":
        m.add(chop(rng, (0.55 * k, 0.65 * k), 1500)).add(lp(drop(rng, 0.10, 200, 2600, (0.55, 0.7)), 2000), 0.008, -5)
    elif kind == "wax":
        m.add(lp(rec("perc_impact1"), 700)).add(lp(sand(rng, (0.5, 0.6), 900), 700), 0.0, -4).add(lp(drop(rng, 0.06, 160, 1500, (0.5, 0.6)), 1200), 0.01, -10)
    elif kind == "coral":
        m.add(ping("default_gravel_dig.2", 0.85 * k, 0.07 * L)).add(ping("default_dig_cracky.2", 1.0 * k, 0.03), 0.0, -2).add(ping("default_ice_dig.2", 0.75 * k, 0.05), 0.014, -7)
    elif kind == "paper":
        x = rec("default_dig_snappy")
        m.add(fade(hp(speed(x, 1.25 * k), 1200), 0.002, 0.05, 0.08 * L)).add(lp(rec("perc_snap2"), 2600), 0.0, -7)
    elif kind == "coin":
        for i in range(9 if big else 5):
            m.add(ping("default_dig_metal", rng.uniform(1.5, 2.1) * k, 0.03, 2000), 0.016 * i * rng.uniform(0.6, 1.5), -1.8 * i).add(blade(rng.uniform(2300, 3100) * k, 0.10, 0.5, rng, 0.5), 0.016 * i, -13 - 1.5 * i)
    elif kind == "reed":
        for i in range(8 if big else 4):
            m.add(plank(sole(rng, (1.1, 1.5), 4200), rng, rng.uniform(230, 330) * k, 0.4), 0.02 * i, -2.2 * i)
        m.add(twigs(rng, 0.06), 0.01, -8)
    else:  # flint
        m.add(ping("fire_flint_and_steel", 1.1 * k, 0.05, 900)).add(ping("default_dig_cracky.2", 1.6 * k, 0.02), 0.0, -1).add(fade(hp(gravel(rng, (1.1, 1.4)), 1800), 0.002, 0.02, 0.05 * L), 0.015, -12)
    return m.x


def blow(kind, rng, big):
    heavy = kind in ("iron", "stone", "wax", "bronze", "water", "wood", "sap")
    m = Mix(2.0).add(struck(kind, rng, big), 0.0, 0).add(flesh(rng, big), 0.003, 1 if big else 0 if heavy else -2)
    if big:
        m.add(speed(rec("perc_impact1"), 0.8), 0.0, -3).add(thud(48, 0.22, rng), 0.02, -2)
        return room(m.x, 0.9, -19, rng, 4600), -9.0
    return room(m.x, 0.35, -26, rng, 4200), -11.0


def fights(id, rng):
    m = Mix(3.0)
    cut = lambda n, s=1.0, d=0.08, f=0: fade(hp(speed(trim(rec(n)), s), f) if f else speed(trim(rec(n)), s), 0.0005, 0.01, d)
    if id == "parry":
        # Two edges meet, slide, and ring against each other.
        m.add(cut("default_place_node_metal.1", 1.35, 0.05, 700)).add(cut("default_dig_metal", 1.0, 0.07, 800), 0.004, -1).add(cut("default_tool_breaks.2", 1.2, 0.05, 900), 0.0, -8)
        m.add(blade(1870, 0.42, 1.8, rng, 0.7), 0.0, -8).add(blade(2240, 0.34, 1.6, rng, 0.7), 0.012, -11).add(fade(bp(noise(0.3, rng), 4200, 9500), 0.01, 0.03, 0.06), 0.01, -21).add(thud(120, 0.03, rng), 0.0, -9)
        return room(m.x, 0.8, -19, rng, 7000), -9.5
    if id == "glint":
        # Light runs along an edge: a fine, short ring that is heard through a fight and is gone before the blow.
        m.add(blade(3150, 0.22, 2.2, rng, 0.5), 0.0, -2).add(blade(4720, 0.12, 1.6, rng, 0.5), 0.012, -8).add(fade(hp(noise(0.05, rng), 6500), 0.002, 0.0, 0.03), 0.0, -20)
        return room(m.x, 0.5, -24, rng, 7000), -17.0
    if id == "riposte":
        # In before the other blade is back: a rush, a deep cut, and the ring of the draw.
        m.add(air(0.20, 2300, rng, 0.6, 0.22), 0.0, -6).add(cutting(rng, True), 0.10, -1).add(cut("default_dig_metal", 1.0, 0.07, 700), 0.10, -2).add(flesh(rng, True), 0.105, 0).add(lp(rec("perc_impact1"), 1800), 0.10, -3).add(blade(1560, 0.5, 1.5, rng, 0.6), 0.11, -12)
        return room(m.x, 1.1, -18, rng, 5600), -9.0
    if id == "block":
        m.add(cut("doors_steel_door_close", 1.35, 0.05)).add(cut("default_dug_metal.2", 1.5, 0.06), 0.0, -3).add(chop(rng, (0.7, 0.8), 1500), 0.0, -5).add(thud(104, 0.045, rng), 0.0, -2).add(blade(980, 0.07, 0.5, rng, 0.5), 0.0, -16)
        return room(m.x, 0.35, -25, rng), -11.0
    if id == "guard_break":
        m.add(cut("default_dig_cracky.1", 0.7, 0.06)).add(cut("doors_steel_door_close", 0.9, 0.12), 0.0, -2)
        for i in range(5):
            m.add(chop(rng, (0.7, 1.2), 3600), 0.018 * i * rng.uniform(0.7, 1.5), -3 - 2 * i)
        m.add(cut("default_tool_breaks.1", 0.8, 0.12), 0.02, -6).add(thud(60, 0.14, rng), 0.0, -1).add(blade(720, 0.25, 1.0, rng, 0.6), 0.0, -15)
        return room(m.x, 0.8, -20, rng), -9.0
    if id == "hurt":
        return m.add(rec("player_damage")).add(thud(88, 0.07, rng), 0.0, -3).add(cloth(0.3, rng, 3), 0.02, -13).x, -11.0
    if id == "kill":
        m.add(flesh(rng, True), 0.0, -3).add(cloth(0.7, rng, 5), 0.12, -9).add(thud(56, 0.12, rng), 0.42, -1).add(lp(sand(rng, (0.5, 0.6), 1000), 900), 0.43, -6).add(cut("default_dig_metal", 0.8, 0.05, 1200), 0.52, -20)
        return room(m.x, 0.6, -24, rng), -12.5
    if id == "boss_down":
        m = Mix(9.0).add(rec("perc_impact1"), 0.0, 0).add(speed(rec("tnt_explode"), 0.62), 0.05, -4).add(thud(40, 0.7, rng), 0.05, 0).add(NOTES(116, 36, 122, 2.0, 5.0), 0.05, -3).add(speed(rec("perc_bell"), 0.36), 0.25, -5).add(grains(["default_gravel_dug.1", "default_gravel_dug.3", "default_dig_cracky.1"], 2.4, 90, rng, lambda t: (1 - t) ** 2, 0.4, 0.9, 0.2), 0.2, -11)
        return room(m.x, 3.4, -13, rng), -9.0
    if id == "phase":
        m = Mix(5.0).add(lp(rec("ambi_dark_woosh"), 2600), 0.0, -3).add(NOTES(116, 38, 118, 1.5, 3.0), 1.27, 0).add(speed(rec("perc_bell"), 0.42), 1.27, -5).add(thud(44, 0.5, rng), 1.27, -1)
        return room(m.x[int(0.35 * R):], 2.4, -14, rng), -10.0
    if id == "unblockable":
        # A low horn of a breath and a blade that is drawn too slowly.
        m.add(NOTES(60, 43, 105, 0.9, 1.6), 0.0, 0).add(NOTES(60, 44, 100, 0.9, 1.6), 0.0, -2).add(fade(bp(noise(0.8, rng), 3000, 8200), 0.35, 0.4, 0.1), 0.0, -13).add(NOTES(116, 40, 118, 0.6, 1.2), 0.0, -3).add(blade(1500, 0.5, 1.2, rng), 0.35, -15)
        return room(m.x, 0.9, -19, rng), -10.0
    if id == "expose":
        return room(m.add(cut("default_dig_cracky.3", 0.9, 0.05)).add(cut("default_tool_breaks.3", 0.9, 0.10), 0.0, -3).add(speed(rec("perc_bell"), 1.1)[:int(1.6 * R)], 0.02, -10).add(NOTES(47, 45, 115, 0.8, 1.4), 0.0, -2).x, 0.9, -20, rng), -10.5
    if id == "pincer":
        return room(m.add(air(0.32, 1900, rng, 0.7, 0.25)).add(cut("default_place_node_metal.1", 1.2, 0.06, 600), 0.29, -1).add(blade(1500, 0.3, 1.0, rng), 0.29, -10).add(thud(80, 0.07, rng), 0.29, -2).x, 0.8, -20, rng), -10.5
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
    if id == "swap":
        # Steel leaves the sheath.
        x = bp(noise(0.26, rng), 2600, 8800) * np.linspace(0.3, 1.0, int(0.26 * R)) ** 1.5
        return m.add(fade(x, 0.02), 0.0, -8).add(fade(bp(rec("fire_flint_and_steel")[int(0.15 * R):], 1200, 9000), 0.01, 0.1, 0.05), 0.02, -9).add(cloth(0.25, rng, 2), 0.0, -9).add(blade(1950, 0.22, 0.8, rng, 0.5), 0.22, -13).add(cut("default_dig_metal", 1.4, 0.03, 1500), 0.22, -9).x, -15.0
    if id == "ground":
        m.add(speed(rec("tnt_explode"), 0.9), 0.0, -2).add(rec("perc_impact1"), 0.0, 0).add(thud(46, 0.3, rng), 0.0, 1).add(grains(["default_gravel_dug.1", "default_gravel_dug.3", "default_dig_cracky.3", "default_gravel_dig.1"], 1.2, 80, rng, lambda t: (1 - t) ** 2, 0.5, 1.0, 0.16), 0.03, -9)
        return room(m.x, 1.2, -19, rng), -8.5
    if id == "wave":
        return room(m.add(air(0.8, 620, rng, 0.42, 0.28, 0.9)).add(rec("ambi_swoosh")[int(0.4 * R):], 0.0, -4).x, 0.7, -21, rng), -12.5
    if id == "volley":
        for i in range(4):
            m.add(air(0.24, rng.uniform(1700, 2400), rng, 0.4, 0.2, 0.2), 0.05 * i, -1.5 * i)
        return m.x, -13.5
    if id == "break":
        for i in range(8):
            m.add(cut(["default_dig_cracky.1", "default_dig_choppy.1", "default_dig_choppy.3", "default_dig_cracky.3"][i % 4], rng.uniform(0.6, 1.1), 0.05), 0.022 * i * rng.uniform(0.6, 1.5), -1.6 * i)
        m.add(fade(gravel(rng, (0.6, 0.8)), 0.002, 0.08, 0.12), 0.08, -8).add(thud(66, 0.1, rng), 0.0, -2).add(chop(rng, (0.5, 0.6), 1800), 0.30, -10)
        return room(m.x, 0.6, -22, rng), -10.0
    if id == "art":
        return room(m.add(air(0.55, 1100, rng, 0.5, 0.25, 0.5)).add(NOTES(116, 48, 100, 0.8, 1.2), 0.16, -5).add(speed(rec("perc_bell2"), 0.9)[:int(1.2 * R)], 0.12, -11).x, 1.1, -18, rng), -12.5
    if id == "down":
        return room(Mix(5.0).add(flesh(rng, True), 0.0, -2).add(speed(rec("perc_bell"), 0.33), 0.1, -4).add(thud(42, 0.5, rng), 0.0, -2).add(cloth(0.8, rng, 4), 0.4, -12).add(thud(52, 0.12, rng), 0.85, -5).x, 2.6, -14, rng), -11.0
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


# ---- Bows and guns, tools and doors ----

def arms(id, rng):
    m = Mix(3.4)
    cut = lambda n, s=1.0, d=0.08, f=0: fade(hp(speed(trim(rec(n)), s), f) if f else speed(trim(rec(n)), s), 0.0005, 0.01, d)
    click = lambda s=1.4, d=0.02: cut("default_dig_metal", s, d, 1100)
    if id == "string_pull": return m.add(fade(bp(speed(rec("doors_door_open"), 1.35), 300, 3800), 0.03), 0.0).add(cloth(0.4, rng, 2), 0.0, -8).x, -18.5
    if id in ("string_loose", "string_deep"):
        low = id == "string_deep"
        m.add(NOTES(105 if not low else 106, 45 if low else 52, 120, 0.05, 0.5), 0.0).add(lp(rec("perc_snap2"), 2200), 0.0, -4).add(air(0.34, 1500 if low else 1900, rng, 0.25, 0.22, 0.3), 0.01, -5).add(thud(90 if low else 130, 0.04, rng), 0.0, -6)
        return m.x, -12.5 if low else -13.5
    if id == "latch": return m.add(cut("default_chest_close", 1.4, 0.06)).add(click(1.2), 0.0, -3).add(chop(rng, (0.9, 1.0), 2600), 0.012, -2).add(air(0.25, 2200, rng, 0.25, 0.2), 0.02, -9).x, -12.5
    if id == "winding":
        for i in range(7): m.add(click(1.5 + 0.04 * i, 0.015), 0.095 * i, -2).add(chop(rng, (1.2, 1.4), 3000), 0.095 * i, -9)
        return m.add(bp(speed(rec("doors_door_open"), 0.7), 200, 2600), 0.0, -9).x, -15.5
    if id == "bolt_seat": return m.add(sand(rng, (1.2, 1.4), 3600), 0.0, -8).add(chop(rng, (1.1, 1.2), 3600), 0.16, 0).add(click(1.6), 0.165, -8).x, -15.5
    if id == "powder": return m.add(chop(rng, (1.6, 1.8), 5000), 0.0, -4).add(grains(["default_sand_footstep.1", "default_sand_footstep.3"], 0.5, 60, rng, None, 1.3, 1.9, 0.05), 0.08, 0).x, -18.5
    if id == "ball":
        for i in range(4): m.add(click(1.0 - 0.08 * i, 0.03), 0.06 * i, -1.5 * i)
        return m.add(thud(150, 0.02, rng), 0.24, -5).x, -16.0
    if id == "ram":
        for i in range(3): m.add(bp(sand(rng, (1.1, 1.3), 5200), 700, 5000), 0.24 * i, -6).add(cut("default_metal_footstep.2", 1.3, 0.05), 0.24 * i + 0.12, 0).add(chop(rng, (0.9, 1.0), 2200), 0.24 * i + 0.12, -6)
        return m.x, -15.0
    if id == "ready": return m.add(click(1.3, 0.03)).add(cut("doors_steel_door_open", 1.7, 0.05), 0.07, 0).add(blade(1350, 0.08, 0.3, rng), 0.07, -14).x, -15.0
    if id == "dry": return m.add(click(1.2, 0.02)).add(chop(rng, (1.3, 1.5), 3000), 0.004, -6).x, -16.5
    if id in ("musket", "report"):
        far_ = id == "musket"
        m.add(fade(lp(noise(0.4, rng), 9000, 1), 0.0002, 0.004, 0.022), 0.0, 0).add(speed(trim(rec("tnt_explode"), 0.3), 1.45), 0.0, 1).add(thud(62, 0.09, rng), 0.0, 1).add(cut("tnt_ignite", 1.0, 0.10, 1500), 0.0, -14)
        x = room(m.x, 1.6 if far_ else 1.9, -11 if far_ else -14, rng, 3800)
        return (lp(x, 3400, 1) if far_ else x), -7.0
    if id == "whirl":
        for i in range(3): m.add(air(0.21, 620, rng, 0.5, 0.25, 0.6), 0.17 * i)
        return m.x, -17.0
    if id == "blow": return m.add(fade(bp(noise(0.16, rng), 600, 3600, 1), 0.004, 0.01, 0.035)).add(air(0.24, 2600, rng, 0.25, 0.2, 0.1), 0.02, -7).x, -16.0
    if id == "stick": return m.add(cut("default_dig_choppy.1", 1.0, 0.06)).add(plank(sole(rng, (1.0, 1.1), 3200), rng, 190, 0.2), 0.0, -3).add(modes([58, 121], [1, .4], [.10, .06], 0.4, rng) * (1 + np.sin(2 * np.pi * 27 * np.arange(int(0.4 * R)) / R)), 0.01, -13).x, -13.0
    if id == "clatter":
        t = 0.0
        for i in range(6): m.add(chop(rng, (1.3, 1.8), 6000) if i % 2 else click(rng.uniform(1.4, 1.8), 0.03), t, -2.6 * i); t += 0.12 * 0.74 ** i
        return m.x, -15.0
    if id == "gather": return m.add(cloth(0.3, rng, 3)).add(chop(rng, (1.7, 2.0), 5200), 0.12, -7).add(chop(rng, (1.7, 2.1), 5200), 0.18, -9).x, -18.0
    if id == "alarm":
        for i in range(4): m.add(speed(trim(rec("perc_bell")), 1.0)[:int(1.2 * R)], 0.24 * i, 0).add(click(1.0), 0.24 * i, -12)
        return room(m.x, 1.2, -18, rng), -10.5
    if id == "clack":
        t, gap, g = 0.0, 0.15, 0.0
        for i in range(5): m.add(cut("default_dig_cracky.%d" % (i % 3 + 1), 1.2 + 0.08 * i, 0.03), t, g); t += gap; gap *= 0.62; g -= 4
        return room(m.x, 0.5, -22, rng), -13.0
    if id in ("winch", "gates", "grind"):
        n = {"winch": 1.8, "gates": 3.0, "grind": 2.4}[id]
        if id != "grind":
            for i in range(int(n / 0.13)): m.add(cut("default_metal_footstep.%d" % (i % 3 + 1), rng.uniform(1.0, 1.2), 0.05), 0.13 * i + rng.uniform(0, 0.02), -3).add(chop(rng, (0.8, 1.0), 1800), 0.13 * i, -6)
            m.add(bp(speed(rec("doors_door_open"), 0.55), 150, 2400), 0.1, -4).add(bp(speed(rec("doors_door_open"), 0.45), 150, 2000), 0.8, -5)
        else:
            m.add(lp(grains(["default_dig_cracky.1", "default_gravel_dig.1", "default_gravel_dug.3", "default_dig_cracky.3"], n, 260, rng, lambda t: 0.5 + 0.5 * np.sin(np.pi * t), 0.35, 0.6, 0.16), 2600)).add(lp(noise(n, rng), 90, 2) * np.hanning(int(n * R)), 0.0, -5)
        if id == "gates": m.add(rec("doors_steel_door_close"), 2.7, 0).add(thud(58, 0.2, rng), 2.7, 0)
        return room(m.x, 0.7, -21, rng), -12.0
    if id == "bolt":
        return room(m.add(bp(speed(rec("doors_door_open"), 0.6), 200, 3000), 0.0, -4).add(rec("doors_door_close"), 0.40, 0).add(cut("doors_steel_door_close", 1.2, 0.08), 0.62, -3).x, 0.8, -21, rng), -12.5
    if id == "switch": return room(m.add(cut("doors_steel_door_close", 1.1, 0.12)).add(cut("default_place_node_metal.1", 0.8, 0.10), 0.12, -2).add(speed(rec("perc_bell2"), 0.8)[:int(1.0 * R)], 0.12, -14).x, 0.8, -20, rng), -12.5
    if id == "plate": return room(m.add(cut("default_dig_cracky.1", 0.5, 0.06)).add(thud(62, 0.12, rng), 0.0, 0).add(cut("default_dig_cracky.3", 0.55, 0.06), 0.16, -2).add(lp(gravel(rng, (0.6, 0.7)), 2600), 0.05, -9).x, 0.8, -20, rng), -12.0
    if id == "sails":
        for i in range(3): m.add(air(0.55, 420, rng, 0.5, 0.25, 1.0), 0.45 * i, -2)
        return m.add(bp(speed(rec("doors_door_open"), 0.5), 150, 2200), 0.2, -5).x, -13.5
    if id == "afloat": return m.add(splash(rng, 0.7)).add(bp(speed(rec("doors_door_open"), 0.55), 150, 2000), 0.4, -7).add(thud(74, 0.09, rng), 0.5, -4).x, -12.5
    if id in ("crumble", "rockfall", "crack"):
        n = 1.7
        m.add(cut("default_dig_cracky.1", 0.45, 0.10)).add(thud(50, 0.22, rng), 0.0, 1).add(speed(rec("tnt_explode"), 1.1), 0.0, -6 if id != "crack" else -14)
        for i in range(14 if id != "crack" else 6): m.add(cut("default_dig_cracky.%d" % (i % 3 + 1), rng.uniform(0.4, 0.95), 0.05), rng.uniform(0.05, 1.1), rng.uniform(-12, -3))
        m.add(grains(["default_gravel_dug.1", "default_gravel_dug.2", "default_gravel_dug.3", "default_gravel_dig.1"], n, 130, rng, lambda t: (1 - t) ** 1.5, 0.45, 0.9, 0.16), 0.02, -5)
        return room(m.x, 0.9, -20, rng), -10.0
    if id == "rootfall":
        for i in range(8): m.add(chop(rng, (0.6, 1.1), 2600), 0.09 * i * rng.uniform(0.6, 1.4), -3 - i)
        return m.add(bp(speed(rec("doors_door_open"), 0.6), 200, 2600), 0.0, -3).add(thud(60, 0.14, rng), 0.7, 0).add(twigs(rng, 0.1), 0.7, -8).x, -12.0
    if id == "knock": return m.add(cut("default_dig_cracky.3", 0.6, 0.05)).add(thud(84, 0.05, rng), 0.0, -2).x, -12.5
    if id == "deepknock": return room(m.add(rec("perc_impact1"), 0.1, 0).add(thud(44, 0.36, rng), 0.1, 1).add(cut("default_dig_cracky.1", 0.4, 0.1), 0.1, -5).x, 1.4, -16, rng), -9.5
    if id == "cage":
        for i in range(10): m.add(plank(sole(rng, (1.0, 1.4), 4000), rng, 220 + 18 * i, 0.4), 0.055 * i, -4 + 0.4 * i)
        return m.x, -12.5
    if id == "arrowfall":
        for i in range(7): m.add(cut("default_dig_choppy.%d" % (i % 3 + 1), rng.uniform(1.1, 1.5), 0.04), 0.03 * i * rng.uniform(0.6, 1.4), -1.5 * i).add(air(0.2, 2200, rng, 0.5, 0.2, 0.1), 0.03 * i, -9)
        return m.x, -13.0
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
    if id in ("thunder", "storm"):
        near = id == "thunder"
        n = 2.4 if near else 5.4
        t = np.arange(int(n * R)) / R
        roll = np.clip(1 + 1.1 * lp(rng.standard_normal(len(t)), 5, 2) / 0.011, 0, 4) * np.exp(-t / (0.55 if near else 1.5))
        m.add(lp(noise(n, rng), 150 if not near else 240, 2) * roll * np.minimum(1, t / (0.002 if near else 0.09)), 0.0, 0).add(speed(rec("tnt_explode"), 0.42 if not near else 0.8), 0.0, -3)
        if near:
            for i in range(16): m.add(fade(lp(noise(0.06, rng), rng.uniform(3000, 11000), 1), 0.0002, 0.001, rng.uniform(0.003, 0.012)), 0.007 * i * rng.uniform(0.5, 1.5), rng.uniform(-9, 0) - 0.5 * i)
        return room(m.x, 2.0 if near else 3.6, -16, rng, 2600), -9.0 if near else -10.5
    if id == "arc":
        for i in range(24): m.add(fade(hp(noise(0.02, rng), rng.uniform(1500, 5000), 1), 0.0002, 0.0005, rng.uniform(0.001, 0.005)), 0.35 * rng.uniform(0, 1) ** 1.5, rng.uniform(-12, 0))
        x = bp(noise(0.35, rng), 900, 7000, 1) * (np.sin(2 * np.pi * 118 * np.arange(int(0.35 * R)) / R) > 0.55)
        return m.add(fade(x, 0.001, 0.05, 0.08), 0.0, -8).x, -13.0
    if id in ("fire", "kindle"):
        big = id == "fire"
        x = rec("fire_large" if big else "fire_fire.1")
        a = int(rng.integers(0, len(x) - int(1.6 * R)))
        m.add(fade(x[a:a + int(1.6 * R)], 0.03, 0.5, 0.35), 0.03, -2).add(air(0.6, 420, rng, 0.35, 0.30, 1.3), 0.0, -1 if big else -4).add(cut("tnt_ignite", 0.9, 0.25), 0.02, -13)
        if big: m.add(speed(rec("tnt_explode"), 1.2), 0.05, -5).add(thud(60, 0.14, rng), 0.05, -4)
        return m.x, -10.0 if big else -13.0
    if id in ("frost", "freeze", "ice_crack", "ice_gone", "glasswall"):
        n = {"frost": 12, "freeze": 16, "ice_crack": 5, "ice_gone": 9, "glasswall": 14}[id]
        if id in ("ice_crack", "ice_gone"): m.add(cut("default_ice_dug", 0.55, 0.12)).add(cut("default_dig_cracky.2", 0.8, 0.04), 0.0, -2).add(thud(80, 0.08, rng), 0.0, -4)
        for i in range(n):
            t = 0.045 * i * rng.uniform(0.7, 1.3)
            m.add(cut("default_ice_dig.%d" % (i % 3 + 1), rng.uniform(0.8, 1.5), 0.04), t, rng.uniform(-12, -4)).add(cut("default_break_glass.%d" % (2 if i % 2 else 3), rng.uniform(1.0, 1.5), 0.05, 1800), t, rng.uniform(-20, -11))
        if id in ("frost", "freeze"): m.add(fade(hp(noise(0.9, rng), 2600, 1), 0.12, 0.2, 0.2), 0.0, -17).add(grains(["default_snow_footstep.2", "default_snow_footstep.5"], 0.8, 24, rng, None, 0.9, 1.5, 0.12), 0.05, -5)
        if id == "ice_gone": m.add(splash(rng, 0.85), 0.12, -4)
        return room(m.x, 0.9, -21, rng, 8000), -12.0
    if id in ("gale", "gust"):
        n = 1.4 if id == "gale" else 2.6
        m.add(air(n, 420, rng, 0.42, 0.28, 1.0, 0.5)).add(air(n * 0.8, 1500, rng, 0.45, 0.25, 0.3, 0.5), 0.08, -6).add(lp(rec("ambi_swoosh"), 1800), 0.0, -7)
        if id == "gust": m.add(grains(["default_dig_snappy"], 1.8, 40, rng, lambda t: np.sin(np.pi * t), 0.6, 1.1, 0.08), 0.4, -13)
        return m.x, -12.0
    if id == "react": return room(m.add(speed(rec("tnt_explode"), 1.15)).add(cut("default_break_glass.3", 0.8, 0.15, 400), 0.0, -6).add(thud(52, 0.24, rng), 0.0, 0).add(air(0.7, 700, rng, 0.2, 0.25, 0.8), 0.0, -8).x, 1.2, -18, rng), -9.0
    if id in ("flood", "surge"):
        n = 1.6 if id == "flood" else 2.2
        m.add(splash(rng, 0.62)).add(splash(rng, 0.8), 0.16, -3).add(lp(noise(n, rng), 900, 1) * np.sin(np.pi * np.linspace(0, 1, int(n * R)) ** 0.6) ** 1.6, 0.0, -5).add(thud(58, 0.2, rng), 0.0, -2)
        for i in range(8): m.add(drop(rng, 0.14, 250, 6000), 0.1 + 0.13 * i, -9 - i)
        return m.x, -10.5
    if id == "heave":
        m.add(thud(44, 0.35, rng), 0.0, 0).add(lp(noise(1.2, rng), 70, 2) * np.hanning(int(1.2 * R)), 0.0, -3)
        for i in range(12): m.add(cut("default_dig_cracky.%d" % (i % 3 + 1), rng.uniform(0.4, 0.8), 0.07), 0.05 * i * rng.uniform(0.7, 1.4), rng.uniform(-10, -2))
        return room(m.add(grains(["default_gravel_dug.1", "default_gravel_dug.3", "default_gravel_dig.1"], 1.2, 90, rng, lambda t: 1 - t, 0.5, 0.9, 0.16), 0.05, -7).x, 0.9, -20, rng), -10.0
    if id == "thread": return m.add(NOTES(107, 55, 110, 0.8, 1.2)).add(NOTES(107, 62, 100, 0.8, 1.2), 0.07, -2).add(air(0.4, 1500, rng, 0.4, 0.25, 0.2), 0.02, -9).x, -13.0
    if id == "bind": return m.add(NOTES(106, 50, 120, 0.12, 0.6)).add(cloth(0.35, rng, 4), 0.02, -5).add(bp(speed(rec("doors_door_open"), 1.0), 200, 3000), 0.04, -8).x, -13.0
    if id == "unbind": return m.add(NOTES(106, 67, 122, 0.1, 0.5)).add(rec("perc_snap2"), 0.0, -2).add(cloth(0.2, rng, 2), 0.02, -9).x, -13.0
    if id == "thicket":
        for i in range(12): m.add(twigs(rng, 0.05), 0.045 * i, rng.uniform(-7, 0)).add(chop(rng, (1.2, 1.7), 4600), 0.045 * i, rng.uniform(-16, -9))
        return m.x, -13.0
    if id == "dawn":
        for i, k in enumerate((72, 76, 79, 84)): m.add(NOTES(14, k, 90, 1.6, 2.4), 0.08 * i, -2 * i)
        return room(m.add(air(1.2, 1200, rng, 0.4, 0.3, 0.3), 0.0, -9).x, 1.8, -14, rng), -12.5
    if id == "fades": return m.add(fade(hp(rec("default_furnace_active")[:int(0.9 * R)], 300), 0.01, 0.1, 0.2), 0.0, -4).add(fade(bp(noise(0.9, rng), 900, 6000, 1), 0.02, 0.08, 0.16), 0.0, 0).x, -15.5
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
    if id == "wake": return m.add(drop(rng, 0.14, 300, 4000)).add(drop(rng, 0.1, 500, 5000), 0.15, -5).x, -15.5
    if id == "owed":
        for i in range(3): m.add(cut("default_dig_metal", 1.9 - 0.2 * i, 0.04, 2000), 0.07 * i, -3 * i).add(blade(2600 - 240 * i, 0.12, 0.5, rng), 0.07 * i, -9 - 2 * i)
        return m.x, -15.0
    raise KeyError(id)


# ---- Pages, news and bells: wood, paper, strings ----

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
    if id == "toll": return room(m.add(speed(trim(rec("perc_bell")), 0.30), 0.0).add(speed(trim(rec("perc_bell")), 0.601), 0.0, -9).add(NOTES(14, 43, 110, 6.0, 8.0), 0.0, -11).add(thud(62, 0.12, rng), 0.0, -8).add(tap(0.5, 0.05), 0.0, -14).x, 3.4, -13, rng), -10.0
    if id == "shrine": return room(m.add(speed(trim(rec("perc_bell2")), 0.62)).add(speed(trim(rec("perc_bell2")), 0.93), 0.36, -5).x, 2.8, -13, rng), -13.5
    if id == "bell": return room(m.add(speed(trim(rec("perc_bell2")), 1.0)).x, 1.8, -16, rng), -13.5
    if id == "horn":
        m.add(NOTES(60, 50, 100, 2.0, 2.8)).add(NOTES(58, 38, 84, 2.0, 2.8), 0.0, -6)
        return room(m.x, 2.4, -11, rng, 2600), -13.5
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
    for f in ("tile", "wood", "stone", "leaf", "ash", "snow", "water", "wire", "wet", "mud", "sand", "grit", "root", "salt", "silt"):
        for c in TAKES:
            t["step_%s_%s" % (f, c)] = (lambda rng, f=f: step(f, rng), 0.7)
    for f in ("", "soft", "wet", "wood", "sand", "snow", "mud"):
        for c in "abcd":
            t["hoof_%s%s" % (f + "_" if f else "", c)] = (lambda rng, f=f: hoof(f, rng), 0.8)
    for c in "abcd":
        t["paw_" + c] = (lambda rng: paw(False, rng), 0.5)
        t["paw_hard_" + c] = (lambda rng: paw(True, rng), 0.5)
    for k in ("steel", "bronze", "wire", "wood", "wind", "porcelain", "iron", "stone", "glass", "ice", "string", "water", "sap", "wax", "coral", "paper", "coin", "reed", "flint"):
        t["hit_" + k] = (lambda rng, k=k: blow(k, rng, False), 0.9)
        t["finish_" + k] = (lambda rng, k=k: blow(k, rng, True), 2.2)
    for ids, make, longest in (
            ("jump land land_hard roll roll_perfect dodge_roll dodge_perfect vault grab kick slide dash dodged cloud hook splash grip_low slip mount takedown toss", moves, 2.4),
            ("swing_light swing_heavy swing_huge", lambda rng, id: swing(id, rng), 1.0)):
        for id in ids.split():
            t[id] = (lambda rng, id=id, make=make: make(rng, id), longest)
    for ids, make, longest in (
            ("parry riposte glint block guard_break hurt kill boss_down phase unblockable expose pincer echo echo_hit awaken awaken_end swap ground wave volley break art down fear rewind", fights, 9.0),
            ("cue_none cue_elbow cue_taps cue_lowbell cue_crouch cue_inhale cue_arms cue_draw cue_chant cue_dive cue_scrape cue_flash cue_fan cue_stomp", cues, 2.4),
            ("string_pull string_loose string_deep latch winding bolt_seat powder ball ram ready dry musket report whirl blow stick clatter gather alarm clack winch gates grind bolt switch plate sails afloat crumble rockfall crack rootfall knock deepknock cage arrowfall herd gallop harness", arms, 4.5),
            ("thunder storm arc fire kindle frost freeze ice_crack ice_gone glasswall gale gust react flood surge heave thread bind unbind thicket dawn fades lens mark reveal heal wake owed", powers, 7.0),
            ("breath pant snort chuff howl meow talk humming song whistle birds call_sable call_bracken call_rill call_flint call_slate call_veil", voices, 9.0),
            ("ui_move ui_ok ui_back deny note skill level quest doubt spotted lost found toll shrine bell horn", news, 9.0)):
        for id in ids.split():
            t[id] = (lambda rng, id=id, make=make: make(id, rng), longest)
    return t
