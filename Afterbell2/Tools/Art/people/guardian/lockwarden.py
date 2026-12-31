"""The Lock Warden: a keeper of canal locks, narrow and upright, with the gate of a lock on his back."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "LockWarden", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "lockwarden_".
})


def make(_):
    o = Colossus(1.85, .8, 1.0, 22, (29, 27, 22), gender=1, age=.6, muscle=.75, weight=.40, height=.6, ideal=.4, details={"torso/torso-scale-horiz-incr": .5})
    # The two leaves of the gate, hinged at the posts. They swing away from him.
    o.lids((1, 26, 24), "Back", turn=-100)
    # Stone weights on ropes, outside the posts.
    for s in (-1, 1):
        o.hang("Back", (0, 40 * s, 64), 36, .7)
    return armature(o, wide=1.0)
