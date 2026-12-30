"""The Wax Notary: a notary of running wax in a stole, seals on ribbons at his hips, his scrolls on his back."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "WaxNotary", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "waxnotary_".
})


def make(_):
    o = Colossus(1.78, .8, 1.0, 22, (29, 27, 19), gender=1, age=.7, muscle=.45, weight=.50, height=.5, ideal=.4)
    # The stole: both ends in two lengths.
    for s in (-1, 1):
        a, *_ = o.hang("Chest", (14.6, 10.4 * s, 2), 30, 3, (1, 0, 0), 11); o.below(a, 27, 3, 11)
    # The ribbons with their seals.
    for s in (-1, 1):
        o.hang("Pelvis", (15, 16 * s, 4), 40, 4, (.8, .6 * s, 0), 11)
    return armature(o, wide=1.0)
