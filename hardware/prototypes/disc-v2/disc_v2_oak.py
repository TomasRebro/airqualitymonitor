"""Disc v2 oak front: an oak disc on a black printed carrier. The carrier replaces the printed shell; the rest is the same.
Axes as in disc_v2.py. The grain runs along Z.

    uv run --with cadquery disc_v2_oak.py    # checks the fit, then writes the files
"""
import itertools
import math
from pathlib import Path

import cadquery as cq

import disc_v2 as d
from disc_v2 import B, cy

HERE = Path(__file__).resolve().parent
# Oak front
R_OAK = d.RO + 1.2  # overhangs the carrier, so seasonal movement doesn't show
T_OAK = 8.0
BEVEL = 4.0         # undercut at the back edge: the front looks 4 mm thick from the side
EDGE = 1.2          # rounded front edge
R_SEE = 21.5        # visible radius. The 28.4 mm square window needs 20.1
DISH = 8.0          # how much wider the opening is at the front than at the lens
LIP_T = 1.6         # thickness of the oak edge that covers the lens
R_LENS, T_LENS, LIP = 28.0, 1.5, 1.0    # lens, taped to the carrier. LIP = room around it for the oak to move
# Carrier
CWEB, R_HOLE = 1.2, 26.0
Y_BACK = d.YF - CWEB            # back of the oak = front of the carrier
Y_FRONT = Y_BACK - T_OAK
PAD, UNDER_HEAD, SCREW_LEN = 3.0, 2.4, 8.0              # 3 x 8 mm pan-head wood screws
PILOT_DEPTH = 6.2
FIXED = [(0, 48), (0, -48)]                             # hold the oak on its centre line
SLOTTED = [(47, 22), (-47, 22), (47, -22), (-47, -22)]  # beside the batteries; let it move across the grain
SLOT = 1.2


def slot(x, z, y0, y1, r, m):
    s = cy(x, z, y0, y1, r)
    return s.union(cy(x - m, z, y0, y1, r)).union(cy(x + m, z, y0, y1, r)).union(B(x - m, x + m, y0, y1, z - r, z + r)) if m else s


def make_oak():
    s = cy(0, 0, Y_FRONT, Y_BACK, R_OAK).faces(">Y").edges().chamfer(BEVEL).faces("<Y").edges().fillet(EDGE)
    y = Y_BACK - T_LENS - .2
    dish = [(0, Y_FRONT - 1), (R_SEE + DISH, Y_FRONT - 1), (R_SEE + DISH, Y_FRONT), (R_SEE, y - LIP_T), (R_SEE, y + .1), (0, y + .1)]
    s = s.cut(cq.Workplane("XY").polyline(dish).close().revolve(360, (0, 0, 0), (0, 1, 0)))
    s = s.cut(cy(0, 0, y, Y_BACK + 1, R_LENS + LIP))
    for x, z in FIXED + SLOTTED: s = s.cut(cy(x, z, Y_BACK - PILOT_DEPTH, Y_BACK + 1, 1.0))
    return s


def make_carrier():  # the shell with a flat front, a smaller hole and no lens recess. Same bosses and openings
    s = cy(0, 0, Y_BACK, d.Y1, d.RO).faces("<Y").edges().chamfer(.8).cut(cy(0, 0, d.YF, d.Y1 + 1, d.RI))
    for x, z in d.SH:
        rib = B(-4, 4, d.YF - .5, d.YP - .2, d.RO - 9, d.RO - 1.5).rotate((0, 0, 0), (0, 1, 0), math.degrees(math.atan2(x, z)))
        s = s.union(cy(x, z, d.YF - .5, d.YP - .2, 4.6).union(rib)).cut(cy(x, z, d.YP - 9, d.YP + 1, d.INSERT / 2))
    for x, z in FIXED + SLOTTED:
        m = SLOT if (x, z) in SLOTTED else 0
        s = s.union(slot(x, z, d.YF - .1, d.YF + PAD, 5, m))
        s = s.cut(slot(x, z, Y_BACK - 1, d.YF + PAD + 1, 1.7, m)).cut(slot(x, z, Y_BACK + UNDER_HEAD, d.YF + PAD + 1, 3.4, m))
    s = s.cut(B(d.XU - 6.7, d.XU + 6.7, d.YU - 3.9, d.YU + 3.9, 50, 80).edges("|Z").fillet(3.4))       # USB-C plug
    s = s.cut(cq.Workplane("XY", origin=(d.XB, d.YB - .8, 50)).circle(1.0).extrude(30))                # reset button
    return s.cut(cy(0, 0, Y_BACK - 1, d.YF + 1, R_HOLE))


oak, carrier, screws = make_oak(), make_carrier(), cq.Workplane("XY")
for x, z in FIXED + SLOTTED:
    y = Y_BACK + UNDER_HEAD
    screws = screws.union(cy(x, z, y - SCREW_LEN, y, 1.5)).union(cy(x, z, y, y + 2.2, 3.0))
lens = cy(0, 0, Y_BACK - T_LENS - .1, Y_BACK - .1, R_LENS)
parts = dict(oak=oak, carrier=carrier, oak_screws=screws, lens=lens)


def collisions(new):
    rest = {k: v for k, v in {**d.real, **d.printed, **d.plug_}.items() if k not in ("lens", "shell")}
    every, bad = {**rest, **new}, []
    for a, b in [(a, b) for a in new for b in rest] + list(itertools.combinations(new, 2)):
        if (a, b) == ("oak", "oak_screws"): continue
        v = every[a].intersect(every[b]).val()
        if v and v.Volume() > .01: bad.append(f"{a} hits {b}: {v.Volume():.2f} mm3")
    return bad


def check():
    bad = collisions(parts)
    for n in ("oak", "carrier"):
        if parts[n].solids().size() != 1 or not parts[n].val().isValid(): bad.append(f"{n} is not one valid solid")
    print("oak %.0f g at 0.7 g/cm3, solid under the screw tips %.1f mm" % (oak.val().Volume() / 1000 * .7, T_OAK - SCREW_LEN + UNDER_HEAD))
    print("oak front: %.1f mm across, %.1f mm deep, %.1f mm above the stand's foot" % (2 * R_OAK, d.Y1 - Y_FRONT, -d.ZB - R_OAK))
    for cut, k in (("quarter-sawn", .0018), ("flat-sawn", .00365)):
        print(f"{cut}, 4-point moisture change: {2 * R_OAK * k * 4:.1f} mm over the width, {SLOTTED[0][0] * k * 4:.2f} mm at the slots")
    print("\n".join(bad) if bad else "no collisions")
    return not bad


def export():
    cq.exporters.export(oak, str(HERE / "disc_oak_1_front.step"))
    for p, n in ((oak, "disc_oak_1_front"), (carrier, "disc_oak_2_carrier")):   # front face down on the bed
        p = p.rotate((0, 0, 0), (1, 0, 0), 90)
        cq.exporters.export(p.translate((0, 0, -p.val().BoundingBox().zmin)), str(HERE / f"{n}.stl"), tolerance=.05, angularTolerance=.15)


if __name__ == "__main__":
    if not check(): raise SystemExit(1)
    export()
