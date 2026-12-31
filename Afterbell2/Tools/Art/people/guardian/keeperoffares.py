"""The Keeper of Fares: an immense toll keeper with a balance across his shoulders and a palm that has never been empty."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "KeeperOfFares", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "keeperoffares_".
})


def make(_):
    o = Colossus(1.62, .35, .35, 8, (32, 30, 26), gender=1, age=.6, muscle=.80, weight=1.0, height=.4, ideal=.2, details={"torso/torso-scale-horiz-incr": 1.0, "torso/torso-scale-depth-incr": 1.0, "hands/*-hand-scale-incr": 1.0, "hands/*-hand-fingers-diameter-incr": 1.0})
    # The four fingers of each hand are one lid: modelled half open, they close into the palm and stretch out
    # from there. See Colossus.fingers.
    o.lids((-1, 0, -9), "HandL", "HandR", axis=(0, 1, 0), turn=-22, shut=58)
    # The pans of the balance, and his purse.
    for s in (-1, 1):
        o.hang("Chest", (-12, 55 * s, 43), 50, .9)
    o.hang("Pelvis", (33, 14, -2), 14, 1.2, (1, 0, 0))
    return armature(o, wide=1.25, belly=14)
