"""The clay figure a guardian of the far shore starts as: a body of the right size and one marker for everything that opens or swings. The sculptor
replaces it piece by piece. It is already a whole figure with weights, so that poses, hinges and hooks can be tried before anything is sculpted."""
import numpy as np
import person
from clay import grown, hands, limbless
from colossus import Block, lathe, noise, rod
from dress import Piece
from sculpt import Ball, Line, Loft


def bulk(o, wide=1.0, step=1.0):
    """The body as clay, up to under the head, with hips, knees and shoulders rounded out. `wide` thickens it."""
    H = o.H; cm = lambda p: np.asarray(p) * 100; b = grown(o, step, 6, H["neck02"][2] * 100 + 6, 95, 1.2 * wide)
    for s in "LR":
        a, e, w = (cm(H[f"{n}.{s}"]) for n in ("upperarm01", "lowerarm01", "wrist")); h, k, f = (cm(H[f"{n}.{s}"]) for n in ("upperleg01", "lowerleg01", "foot"))
        b.add(Ball(a, 8.4 * wide), 4).add(Line([a, e, w], np.array([7.2, 5.8, 4.8]) * wide), 3).add(Line([h, k, f + [0, 0, 3]], np.array([10.2, 7.4, 5.4]) * wide), 4)
    return b


def heavy(o, mat, belly, wide=1.2, step=1.0):
    """A trunk so wide that the arms would grow into it. Trunk and arms are clay of their own, and the trunk takes no weight from the arms."""
    H = o.H; cm = lambda p: np.asarray(p) * 100; a, h = cm(H["upperarm01.L"]), cm(H["upperleg01.L"]); w = o.waist * 100; r = 12 + belly; b = Block((-r - 14, -r - 32, 6), (r + 24, r + 32, a[2] + 22), step)
    b.add(Loft([(0, 0, h[2] - 8, h[1] + 9, 13, 12), (belly * .25, 0, w - 4, r + 6, r, 14), (belly * .3, 0, w + 12, r + 5, r - 1, 15), (0, 0, a[2] - 6, a[1] + 5, 14, 15), (0, 0, a[2] + 8, 11, 9, 10), (1, 0, a[2] + 16, 7.5, 7, 7.5)], (1, 0, 0)), 1)
    for s in "LR":
        h, k, f = (cm(H[f"{n}.{s}"]) for n in ("upperleg01", "lowerleg01", "foot")); b.add(Line([h, k, f + [0, 0, 3]], np.array([11.5, 8.0, 5.6]) * wide), 5)
    out = [o.only(b.piece("trunk", mat, 20000), "torso", "legL", "legR", "shinL", "shinR")]
    for s in "LR":
        a, e, w = (cm(H[f"{n}.{s}"]) for n in ("upperarm01", "lowerarm01", "wrist")); q = np.array([a, e, w]); b = Block(q.min(0) - 18, q.max(0) + 18, step); b.add(Ball(a, 9.2 * wide), 1).add(Line([a, e, w], np.array([7.6, 6.2, 4.8]) * wide), 3); out.append(o.only(b.piece("arm", mat, 4000), "torso", "arm" + s, "fore" + s))
    return out


def boots(o, mat, size=1.0):
    """Two plain feet that stand on the ground."""
    out = []
    for s in "LR":
        f = o.H[f"foot.{s}"] * 100; out.append(rod("boot", np.array([[f[0] - 7, f[1], 5.2], [f[0], f[1], 5.8], [f[0] + 9, f[1], 4.8], [f[0] + 19 * size, f[1], 3.4]]) / 100, np.array([.045, .058, .054, .030]) * size, 14, mat, "Foot" + s))
    return out


def markers(o):
    """A rod with a weight for everything that swings, a board for every lid, a wedge for a jaw."""
    out = []; m = o.t.more
    for i, end in enumerate(o.ends):
        n = person.HANG[i]; top = m[n][0]; out += [rod("hook", [top, .5 * (top + end), end], .006, 8, "bronze", n), Piece("weight", *o.t.ball(end, np.ones(3) * .022, 12, 9), "castiron", n)]
    for n in ("LidL", "LidR"):
        if any("lidOn" in x for x in o.notes):
            p, r = m[n]; s = -1 if n == "LidL" else 1; out.append(Piece("hinge", *o.t.ball(p, np.ones(3) * .018, 12, 9), "bronze", n)); a = p + (np.array([.01, .045 * s, 0])) @ r; out.append(rod("board", [p, a, a + np.array([.0, .045 * s, 0]) @ r], [.012, .030, .024], 10, "castiron", n))
    if any("d.jaw" in x for x in o.notes):
        p, r = m["Jaw"]; out.append(rod("jaw", [p, p + np.array([.06, 0, -.03]) @ r, p + np.array([.13, 0, -.035]) @ r], [.045, .040, .018], 12, "castiron", "Jaw"))
    return out


def armature(o, mat="clay", wide=1.0, belly=0.0):
    """Everything together. Only for the beginning."""
    o.add(heavy(o, mat, belly, wide) if belly else limbless(bulk(o, wide).ripple(lambda p: .2 * noise(p, 2.4, 1)).piece("body", mat, 26000), o, 1.95, 1.86)); h = o.H["head"]; crown = h + [.03, 0, .085]
    o.add(Piece("head", *o.t.ball(crown, np.array([.105, .085, .125]), 30, 22), mat, "Head")); o.add(rod("neck", [o.H["neck01"], o.H["neck02"], h + [.01, 0, .02]], np.array([.066, .060, .058]) * wide, 16, mat, "Neck"))
    o.add(lathe(crown + [.10, 0, -.02], [1, 0, -.25], [(.020, 0), (.012, .020), (0, .034)], mat, "Head", 12))  # a nose, so that one sees where it looks
    for p in hands(o, mat, .006, 1.90, .8):
        o.add(o.fingers(p, p.follow[-1]) if any("Joint::HandL" in x for x in o.notes) else p)
    o.add(boots(o, mat)); o.add(markers(o)); return o.done()
