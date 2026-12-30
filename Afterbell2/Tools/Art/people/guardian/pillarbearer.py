"""The Pillar Bearer: a giant bent under a hill of broken stone who fights with what is left of a pillar."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "PillarBearer", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "pillarbearer_".
})


def make(_):
    o = Colossus(1.78, 1.0, 1.0, 14, (29, 27, 28), gender=1, age=.6, muscle=1.0, weight=.80, height=.5, ideal=.3, details={"torso/torso-scale-horiz-incr": 1.0, "torso/torso-scale-depth-incr": .7, "torso/torso-vshape-incr": .6})
    # Two broken chains under the load.
    for s in (-1, 1):
        o.hang("Back", (-14, 22 * s, -34), 26, .6, (-1, 0, 0))
    return armature(o, wide=1.2)
