#!/usr/bin/env python3
"""Builds the game's sounds into Content/Afterbell/Import/Sounds.

    python build.py --notes <folder written by tool_sounds ... --notes> --font MuseScore_General_Full.sf3 [--out folder] [name prefix ...]

Needs numpy, scipy, soundfile and FluidSynth 2. The recordings are in Source, their authors in Docs/Sounds.md.
What has no recipe here is synthesized by Source/AfterbellRules/Private/Sound.cpp.
"""
import argparse
import glob
import multiprocessing
import os

import numpy as np
import soundfile as sf

import kit
import loops
import recipes

HERE = os.path.dirname(os.path.abspath(__file__))
BAND = None
ARGS = None


def ready(args):
    global BAND, ARGS
    ARGS, BAND = args, kit.Band(args.font)

    def note(program, key, velocity, length, seconds):
        # 12 kHz and up is hiss on a single plucked note.
        return kit.lp(BAND.play([(0.0, length, key, velocity, program, 0.0)], seconds).mean(axis=1), 12000)
    recipes.NOTES = recipes.blows.NOTE = note


def write(path, x):
    if path.endswith(".flac"):
        sf.write(path, x, kit.R, subtype="PCM_16")
        return
    with sf.SoundFile(path, "w", kit.R, 1 if x.ndim == 1 else x.shape[1], format="OGG", subtype="VORBIS", compression_level=0.45) as f:
        for i in range(0, len(x), 65536):
            f.write(x[i:i + 65536])


def one(id):
    rng = kit.dice(id)
    if id.startswith(("walk_", "fight_", "boss_")) and id != "boss_down" or id == "title":
        x, level = loops.music(id, os.path.join(ARGS.notes, "S_" + id + ".txt"), BAND, rng)
    elif id.startswith("air_"):
        x, level = loops.ambience(id[4:], rng)
    elif id in ("slide_loop", "rush_loop"):
        x, level = loops.other(id, rng)
    else:
        make, longest = recipes.table()[id]
        x, level = make(rng)
        x = kit.finish(x, level, longest)
        write(os.path.join(ARGS.out, id + ".flac"), x)
        return id, len(x) / kit.R, abs(x).max(), level
    x = x * kit.db(level - loops.average(x))
    x = np.where(abs(x) > 0.7, np.sign(x) * (0.7 + 0.27 * np.tanh((abs(x) - 0.7) / 0.27)), x)
    write(os.path.join(ARGS.out, id + ".ogg"), x)
    return id, len(x) / kit.R, abs(x).max(), level


def names():
    lands = [k + l for k in ("walk_", "fight_", "boss_", "air_") for l in loops.LANDS]
    return list(recipes.table()) + lands + ["title", "slide_loop", "rush_loop"]


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--notes", required=True)
    p.add_argument("--font", required=True)
    p.add_argument("--out", default=os.path.join(HERE, "..", "..", "Content", "Afterbell", "Import", "Sounds"))
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--clean", action="store_true", help="removes files no recipe makes any more")
    p.add_argument("prefix", nargs="*")
    a = p.parse_args()
    os.makedirs(a.out, exist_ok=True)
    todo = [n for n in names() if not a.prefix or n.startswith(tuple(a.prefix))]
    if a.clean:
        for f in glob.glob(os.path.join(a.out, "*.*")):
            if os.path.splitext(os.path.basename(f))[0] not in names():
                os.remove(f)
    with multiprocessing.Pool(a.jobs, ready, (a,)) as pool:
        for id, seconds, peak, level in pool.imap_unordered(one, todo, 1):
            print("%-24s %6.2f s  peak %.2f  level %.1f" % (id, seconds, peak, level), flush=True)
