"""The Copper Herdsman: a herdsman of copper automata, green with age, bells on his belt."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "CopperHerdsman", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "copperherdsman_".
})


def make(_):
    o = Colossus(1.78, .9, 1.0, 24, (29, 27, 24), gender=1, age=.6, muscle=.85, weight=.55, height=.5, ideal=.4, details={"torso/torso-scale-horiz-incr": .5})
    # Three bells on his belt.
    for y in (-15, 0, 15):
        o.hang("Pelvis", (18, y, 8), 22, .8, (1, 0, 0), 13)
    return armature(o, wide=1.05)
