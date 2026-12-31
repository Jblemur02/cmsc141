"""The Reef Knight: a drowned knight in armour that the reef has grown over, chained to his own anchor."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "ReefKnight", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "reefknight_".
})


def make(_):
    o = Colossus(1.78, .9, 1.0, 24, (29, 27, 24), gender=1, age=.55, muscle=.85, weight=.50, height=.5, ideal=.4, details={"torso/torso-scale-horiz-incr": .6, "torso/torso-vshape-incr": .4})
    # Weed and torn cloth: in front, behind and at both hips.
    o.hang("Pelvis", (20, 0, 2), 38, 4, (1, 0, 0), 13); o.hang("Pelvis", (-20, 0, 2), 38, 4, (-1, 0, 0), 13)
    for s in (-1, 1):
        o.hang("Pelvis", (2, 23 * s, 2), 34, 4, (0, s, 0), 13)
    # The last links on the ring round his left shin.
    a, *_ = o.hang("ShinL", (-14, 0, -34), 9, .6, (-1, 0, 0)); o.below(a, 9, .6)
    return armature(o, wide=1.05)
