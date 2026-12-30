"""Builds figures for the game. make.py OUT_FOLDER [LOOK ...]   ("-" for no look, only the tables)

Writes one .abm and its skin pictures per look, plus people.json (surfaces) and People.inc (measurements for the rules).
A guardian of the far shore changes no file that belongs to another: his surfaces go into rows/NAME.json and his measurements into People/NAME.inc.
Needs Blender's Python module, NumPy, SciPy and Pillow, and MPFB2 naming the folder with the CC0 body data."""
import json, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import cast, guardians, look, person, skin, wardrobe

out = sys.argv[1]; names = [n for n in sys.argv[2:] if n != "-"] if len(sys.argv) > 2 else [n for n in cast.LOOKS if n not in guardians.DRAFTS]; os.makedirs(out, exist_ok=True)
# Trial runs into another folder leave the rules alone.
here = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../.."); real = os.path.realpath(out) == os.path.realpath(f"{here}/Content/Afterbell/Import/People"); rules = f"{here}/Source/AfterbellRules/Private" if real else out
if real and guardians.DRAFTS & set(names):
    sys.exit("still clay, not for the game: %s. Take DRAFT out of the file when it is sculpted." % ", ".join(sorted(guardians.DRAFTS & set(names))))
keys = ["hip", "hipW", "waist", "shoulderZ", "shoulderW", "neck", "upper", "fore", "thigh", "shin", "ankle", "lean"]


def measured(path, rows):
    """The table of the rules."""
    with open(path, "w", newline="\n") as f:
        f.write("// Written by Tools/Art/people/make.py: the measurements of every modelled body, in centimetres.\n")
        for n, r in rows:
            f.write('{Look::%s, {%s}},\n' % (n, ", ".join("%.3ff" % r["size"][k] for k in keys)))


os.makedirs(f"{out}/rows", exist_ok=True)
for name in names:
    T = time.time(); look.scene(); make, ratios, size = cast.LOOKS[name]; t, pieces, face, eye = make(None)
    for p in pieces:
        p.mat = {"skin": "Skin_" + name, "eye": "Eye_" + name}.get(p.mat, p.mat)
    frames = person.build(name, t, pieces, out, ratios)
    if face:
        skin.paint(t.h, f"{out}/T_Skin_{name}", **face, size=size)
    if eye:
        skin.eye_picture(f"{out}/T_Eye_{name}_C.jpg", **eye)
    row = {"skin": bool(face), "eye": bool(eye), "size": person.proportions(frames)}
    if name in guardians.OWN:
        row["fabric"] = {k: list(wardrobe.FABRIC[k]) for k in guardians.OWN[name]}; os.makedirs(f"{rules}/People", exist_ok=True); measured(f"{rules}/People/{name}.inc", [(name, row)])
    with open(f"{out}/rows/{name}.json", "w", newline="\n") as f:
        json.dump(row, f, indent=1)
    print(name, round(time.time() - T), "s", flush=True)
if names and all(n in guardians.OWN for n in names):
    sys.exit(0)
# Several of these may run at once, one look each. Whoever finishes last has seen every row. Looks that were made earlier keep the row they have in people.json.
old = json.load(open(f"{out}/people.json"))["looks"] if os.path.exists(f"{out}/people.json") else {}
alone = {k for v in guardians.OWN.values() for k in v}
rows = {"fabric": {k: list(v) for k, v in wardrobe.FABRIC.items() if k not in alone}, "looks": {n: json.load(open(f"{out}/rows/{n}.json")) if os.path.exists(f"{out}/rows/{n}.json") else old[n] for n in sorted(cast.LOOKS) if n not in guardians.OWN and (n in old or os.path.exists(f"{out}/rows/{n}.json"))}}
json.dump(rows, open(f"{out}/people.{os.getpid()}", "w"), indent=1); os.replace(f"{out}/people.{os.getpid()}", f"{out}/people.json")
measured(f"{rules}/People.inc", sorted(rows["looks"].items()))
