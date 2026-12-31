"""The Cave Listener: a blind pale thing on long arms, all ears."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "CaveListener", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "cavelistener_".
})


def make(_):
    o = Colossus(1.78, .5, .5, 14, (37, 37, 20), gender=1, age=.6, muscle=.6, weight=.25, height=.5, ideal=.2, details={"hands/*-hand-scale-incr": 1.0, "hands/*-hand-fingers-length-incr": 1.0})
    # The ears, modelled standing up and out to the sides, fold back against the skull. The mouth is modelled shut.
    o.lids((-1, 6, 9), "Head", turn=70, rattle=1); o.jaw((4, 0, 0))
    # The longest strips of its skirt.
    o.hang("Pelvis", (15, 0, 4), 34, 4, (1, 0, 0), 10); o.hang("Pelvis", (-15, 0, 4), 34, 4, (-1, 0, 0), 10)
    return armature(o, wide=.9)
