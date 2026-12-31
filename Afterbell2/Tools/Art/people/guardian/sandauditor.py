"""The Sand Auditor: a thin official with an abacus for a crown and a ledger that unfolds down to his knees."""
import numpy as np
from armature import armature
from cast import FABRIC
from clay import *
from colossus import *

LOOK, SHARES, DRAFT = "SandAuditor", GIANT, True
FABRIC.update({
    # Surfaces that nobody else wears. Their names begin with "sandauditor_".
})


def make(_):
    o = Colossus(1.83, .7, 1.0, 20, (29, 27, 18), gender=1, age=.7, muscle=.35, weight=.25, height=.6, ideal=.4)
    # The tassels of the abacus.
    for s in (-1, 1):
        o.hang("Head", (14, 38 * s, 18), 23, 1.5)
    # The ledger down his front: three lengths of paper, one below the other.
    a, *_ = o.hang("Pelvis", (17, 0, 10), 30, 4, (1, 0, 0), 11); b, *_ = o.below(a, 30, 4, 11); o.below(b, 26, 4.5, 9)
    return armature(o, wide=.85)
