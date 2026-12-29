"""Builds figures for the game. make.py OUT_FOLDER [LOOK ...]

Writes one .abm and its skin pictures per look, plus people.json (surfaces) and People.inc (measurements for the rules).
Needs Blender's Python module, NumPy, SciPy and Pillow, and MPFB2 naming the folder with the CC0 body data."""
import json, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import look, person, skin, wardrobe

out = sys.argv[1]; names = sys.argv[2:] or list(wardrobe.LOOKS); os.makedirs(out, exist_ok=True)
book = f"{out}/people.json"; rows = json.load(open(book)) if os.path.exists(book) else {"fabric": {}, "looks": {}}
for name in names:
    T = time.time(); look.scene(); make, ratios, size = wardrobe.LOOKS[name]; t, pieces, face, eye = make(None)
    pieces = [person.Piece(p.name, p.v, p.f, {"skin": "Skin_" + name, "eye": "Eye_" + name}.get(p.mat, p.mat), p.follow, p.uv, p.keep) for p in pieces]
    frames = person.build(name, t, pieces, out, ratios)
    if face:
        skin.paint(t.h, f"{out}/T_Skin_{name}", **face, size=size)
    if eye:
        skin.eye_picture(f"{out}/T_Eye_{name}_C.jpg", **eye)
    rows["looks"][name] = {"skin": bool(face), "eye": bool(eye), "size": person.proportions(frames)}
    print(name, round(time.time() - T), "s", flush=True)
rows["fabric"] = {k: list(v) for k, v in wardrobe.FABRIC.items()}
json.dump(rows, open(book, "w"), indent=1)
keys = ["hip", "hipW", "waist", "shoulderZ", "shoulderW", "neck", "upper", "fore", "thigh", "shin", "ankle", "lean"]
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../../Source/AfterbellRules/Private/People.inc"), "w", newline="\n") as f:
    f.write("// Written by Tools/Art/people/make.py: the measurements of every modelled body, in centimetres.\n")
    for n, r in sorted(rows["looks"].items()):
        f.write('{Look::%s, {%s}},\n' % (n, ", ".join("%.3ff" % r["size"][k] for k in keys)))
