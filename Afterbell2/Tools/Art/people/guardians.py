"""The guardians whose bodies are not human. Importing this adds them to the list of looks.

Those of the first shore are listed here. Each of the far shore has a file of its own in the folder guardian, which is found by itself:
    LOOK    the name of the look in the rules
    SHARES  shares of the triangles near, further off and far away: GIANT, RICH or three numbers
    make(_) gives what every look gives, see Colossus.done
    DRAFT   True as long as it is only the clay figure it started as. make.py then refuses to put it into the game
Surfaces that only this one wears start with the name of the file, "lensmaker_glass". Then two people who work at the same time cannot choose the same one."""
import glob, importlib, os
from cast import FABRIC, LOOKS
from colossus import GIANT, RICH
import antler, keel, kiln, regent, sculptor

LOOKS.update({"AntlerKing": (antler.antlerking, GIANT, 1024), "GateSculptor": (sculptor.gatesculptor, GIANT, 1024), "KeelEater": (keel.keeleater, RICH, 1024), "KilnSaint": (kiln.kilnsaint, (.84, .20, .072), 1024), "PorcelainRegent": (regent.regent, RICH, 1024)})

OWN = {}  # look of the far shore -> the surfaces that came with its file
DRAFTS = set()
for path in sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), "guardian", "[a-z]*.py"))):
    name = os.path.basename(path)[:-3]; before = set(FABRIC); module = importlib.import_module("guardian." + name); new = sorted(set(FABRIC) - before); strange = [k for k in new if not k.startswith(name + "_")]
    if strange:
        raise ValueError(f"guardian/{name}.py: its surfaces must be called {name}_..., not {strange}")
    OWN[module.LOOK] = new; LOOKS[module.LOOK] = (module.make, getattr(module, "SHARES", GIANT), 1024)
    if getattr(module, "DRAFT", False):
        DRAFTS.add(module.LOOK)
