"""The Archivist: a stooped keeper of papers with a whole bookcase on his back."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "Archivist", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "archivist_".
})


def make(_):
    o = Colossus(1.78, 1.0, 1.0, 22, (32, 31, 19), gender=1, age=.8, muscle=.35, weight=.35, height=.5, ideal=.4)
    # Strips of paper under the shelf, and two at his belt.
    for y in (-24, -8, 8, 24):
        o.hang("Back", (-16, y, -50), 34, 5, (-1, 0, 0))
    for s in (-1, 1):
        o.hang("Pelvis", (14, 8 * s, 5), 46, 5, (1, 0, 0), 9)
    return armature(o, wide=.95)
