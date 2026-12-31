"""The Lensmaker: a lean man whose head is a great lens behind two shutters, a tripod on his back."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "Lensmaker", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "lensmaker_".
})


def make(_):
    o = Colossus(1.88, .8, 1.0, 20, (29, 27, 19), gender=1, age=.65, muscle=.45, weight=.25, height=.7, ideal=.5)
    # Two shutters in front of the glass, shut as modelled.
    o.lids((17, 22, 7), "Head", turn=112)
    # A plumb line and a spare lens at his belt, then the tails of his coat.
    o.hang("Pelvis", (14, -15, 4), 26, .7, (1, 0, 0), 10); o.hang("Pelvis", (11, 17, 4), 20, 1, (1, 0, 0), 10)
    for s in (-1, 1):
        o.hang("Pelvis", (-14, 8 * s, 2), 42, 3.5, (-1, 0, 0), 11)
    return armature(o, wide=.9)
