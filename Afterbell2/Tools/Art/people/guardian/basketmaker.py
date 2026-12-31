"""The Basket Maker: an old woman in a huge basket, with canes for hair and a lid for a shield."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "BasketMaker", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "basketmaker_".
})


def make(_):
    o = Colossus(1.78, 1.0, 1.0, 24, (31, 30, 23), gender=0, age=.85, muscle=.45, weight=.55, height=.5, ideal=.3)
    # Her knife and a bundle of split canes on cords at the rim of the basket.
    for s in (-1, 1):
        o.hang("Pelvis", (4, 35 * s, 2), 26, 1.2, (0, s, 0))
    return armature(o, wide=1.0)
