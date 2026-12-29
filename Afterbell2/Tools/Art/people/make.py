"""Builds figures for the game. make.py OUT_FOLDER [LOOK ...]   ("-" for no look, only the tables)

Writes one .abm and its skin pictures per look, plus people.json (surfaces) and People.inc (measurements for the rules).
Needs Blender's Python module, NumPy, SciPy and Pillow, and MPFB2 naming the folder with the CC0 body data."""
import json, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import cast, guardians, look, person, skin, wardrobe

out = sys.argv[1]; names = [n for n in sys.argv[2:] if n != "-"] if len(sys.argv) > 2 else list(cast.LOOKS); os.makedirs(out, exist_ok=True)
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
    json.dump({"skin": bool(face), "eye": bool(eye), "size": person.proportions(frames)}, open(f"{out}/rows/{name}.json", "w"), indent=1)
    print(name, round(time.time() - T), "s", flush=True)
# Several of these may run at once, one look each. Whoever finishes last has seen every row. Looks that were made earlier keep the row they have in people.json.
old = json.load(open(f"{out}/people.json"))["looks"] if os.path.exists(f"{out}/people.json") else {}
rows = {"fabric": {k: list(v) for k, v in wardrobe.FABRIC.items()}, "looks": {n: json.load(open(f"{out}/rows/{n}.json")) if os.path.exists(f"{out}/rows/{n}.json") else old[n] for n in sorted(cast.LOOKS) if n in old or os.path.exists(f"{out}/rows/{n}.json")}}
json.dump(rows, open(f"{out}/people.{os.getpid()}", "w"), indent=1); os.replace(f"{out}/people.{os.getpid()}", f"{out}/people.json")
keys = ["hip", "hipW", "waist", "shoulderZ", "shoulderW", "neck", "upper", "fore", "thigh", "shin", "ankle", "lean"]
# Trial runs into another folder leave the rules alone.
here = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../.."); real = os.path.realpath(out) == os.path.realpath(f"{here}/Content/Afterbell/Import/People")
with open(f"{here}/Source/AfterbellRules/Private/People.inc" if real else f"{out}/People.inc", "w", newline="\n") as f:
    f.write("// Written by Tools/Art/people/make.py: the measurements of every modelled body, in centimetres.\n")
    for n, r in sorted(rows["looks"].items()):
        f.write('{Look::%s, {%s}},\n' % (n, ", ".join("%.3ff" % r["size"][k] for k in keys)))
