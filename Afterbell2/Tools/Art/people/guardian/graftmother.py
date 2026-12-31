"""The Graftmother: a tall woman grown from many trees. The names of her grafts hang in her crown."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "Graftmother", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "graftmother_".
})


def make(_):
    o = Colossus(1.82, .8, 1.0, 24, (32, 33, 23), gender=0, age=.6, muscle=.5, weight=.40, height=.5, ideal=.4)
    # Four of the names in her crown.
    for s in (-1, 1):
        o.hang("Head", (12, 17 * s, 36), 14, 3); o.hang("Head", (-10, 25 * s, 38), 14, 3)
    # The apron, in two lengths.
    a, *_ = o.hang("Pelvis", (18, 0, 6), 40, 3.5, (1, 0, 0), 14); o.below(a, 36, 3.5, 14)
    return armature(o, wide=1.0)
