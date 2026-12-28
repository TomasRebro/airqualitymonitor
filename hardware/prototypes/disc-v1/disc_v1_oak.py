"""Disc v1 oak front. Replaces the printed shell; the core and everything on it stay the same.
Same axes as disc_v1.py: X right (seen from front), Y to the back, Z up. mm. The grain runs along Z.

    uv run --with cadquery disc_v1_oak.py    # checks the fit, then writes the files
"""
import math
from pathlib import Path

import cadquery as cq
import ezdxf

import disc_v1 as d
from disc_v1 import cy

HERE = Path(__file__).parent

# Oak front
R_OAK = 81.2        # overhangs the 80 mm carrier, so seasonal movement doesn't show
T_OAK = 10.0
BEVEL = 5.0         # undercut at the back edge: the front looks 5 mm thick from the side
EDGE = 1.2          # rounded front edge
DISH = 10.0         # how much wider the opening is at the front than at the lens
LIP_T = 1.6          # thickness of the oak edge that covers the lens
# Lens
R_LENS, T_LENS = 31.0, 1.5
R_HOLE = 29.3       # hole in the carrier, clear of the display glass (28.7). The lens is taped around it
R_SEE = 22.5        # visible radius. The 28.4 mm square window needs 20.1
LIP = 1.0           # room around the lens for the oak to move
# Carrier
WEB = 1.2
Y_BACK = d.YF - WEB             # back of the oak = front of the carrier
Y_FRONT = Y_BACK - T_OAK
PAD = 3.0                       # extra thickness behind the web at the screws
UNDER_HEAD = 2.4                # plastic between the screw head and the oak
SCREW_LEN = 10.0                # 3 x 10 mm pan-head wood screw
FIXED = [(0, 62), (0, -62)]                             # hold the oak on its centre line
SLOTTED = [(30, 62), (-30, 62), (30, -62), (-30, -62)]  # let it move sideways, across the grain
SLOT = 1.5                                              # movement allowed each way


def slot(x, z, y0, y1, r, extra):
    s = cy(x, z, y0, y1, r)
    if extra:
        s = s.union(cy(x - extra, z, y0, y1, r)).union(cy(x + extra, z, y0, y1, r))
        s = s.union(d.B(x - extra, x + extra, y0, y1, z - r, z + r))
    return s


def make_oak():
    s = cy(0, 0, Y_FRONT, Y_BACK, R_OAK)
    s = s.faces(">Y").edges().chamfer(BEVEL)
    s = s.faces("<Y").edges().fillet(EDGE)
    # The dish runs from the lens out to the front face.
    y_lens = Y_BACK - T_LENS - 0.2
    s = s.cut(d.rev([(0, Y_FRONT - 1), (R_SEE + DISH, Y_FRONT - 1), (R_SEE + DISH, Y_FRONT),
                     (R_SEE, y_lens - LIP_T), (R_SEE, y_lens + 0.1), (0, y_lens + 0.1)]))
    s = s.cut(cy(0, 0, y_lens, Y_BACK + 1, R_LENS + LIP))
    for x, z in FIXED + SLOTTED:
        s = s.cut(cy(x, z, Y_BACK - 8.2, Y_BACK + 1, 1.0))   # 2 mm pilot hole
    return s


def make_carrier():
    s = cy(0, 0, Y_BACK, d.Y1, d.RO).faces("<Y").edges().chamfer(1.0)
    s = s.cut(cy(0, 0, d.YF, d.Y1 + 1, d.RI))
    # Bosses for the core's four screws, as on the printed shell.
    for x, z in d.SH:
        rib = d.B(-4, 4, d.YF - .5, d.YP - .2, d.RO - 16, d.RO - 1.5)
        rib = rib.rotate((0, 0, 0), (0, 1, 0), math.degrees(math.atan2(x, z)))
        rib = rib.cut(cy(0, 0, -50, 50, math.hypot(x, z)))
        s = s.union(cy(x, z, d.YF - .5, d.YP - .2, 4.6).union(rib))
        s = s.cut(cy(x, z, d.YP - 9, d.YP + 1, d.INSERT / 2))
    inside = cy(0, 0, -50, 50, d.RI + .1)
    for x, z in FIXED + SLOTTED:
        move = SLOT if (x, z) in SLOTTED else 0
        s = s.union(slot(x, z, d.YF - .1, d.YF + PAD, 5.5, move).intersect(inside))
        s = s.cut(slot(x, z, Y_BACK - 1, d.YF + PAD + 1, 1.7, move))                  # shank
        s = s.cut(slot(x, z, Y_BACK + UNDER_HEAD, d.YF + PAD + 1, 3.4, move))         # head
    return s.cut(cy(0, 0, Y_BACK - 1, d.YF + 1, R_HOLE))


def make_screws():
    s = cq.Workplane("XY")
    for x, z in FIXED + SLOTTED:
        y = Y_BACK + UNDER_HEAD
        s = s.union(cy(x, z, y - SCREW_LEN, y, 1.5)).union(cy(x, z, y, y + 2.2, 3.0))
    return s


oak, carrier, screws = make_oak(), make_carrier(), make_screws()
lens = cy(0, 0, Y_BACK - T_LENS - .1, Y_BACK - .1, R_LENS)


def volume(a, b):
    return sum(x.Volume() for x in a.intersect(b).vals() if hasattr(x, "Volume"))


def check():
    others = {**{k: v for k, v in d.printed.items() if k != "shell"},
              **{k: v for k, v in d.real.items() if k != "lens"}}
    bad = []
    for name, part in dict(oak=oak, carrier=carrier, lens=lens, screws=screws).items():
        for other, solid in others.items():
            if (v := volume(part, solid)) > .01:
                bad.append(f"{name} hits {other}: {v:.2f} mm3")
    for a, b, n in ((oak, carrier, "oak/carrier"), (oak, lens, "oak/lens"), (carrier, lens, "carrier/lens"),
                    (carrier, screws, "carrier/screws")):
        if (v := volume(a, b)) > .01:
            bad.append(f"{n}: {v:.2f} mm3")
    for n, s in (("oak", oak), ("carrier", carrier)):
        if s.solids().size() != 1 or not s.val().isValid():
            bad.append(f"{n} is not one valid solid")
    print("solid under screw tips: %.1f mm" % (T_OAK - (SCREW_LEN - UNDER_HEAD)))
    print("oak: %.0f cm3, about %.0f g" % (oak.val().Volume() / 1000, oak.val().Volume() / 1000 * .7))
    print("depth: %.1f mm (printed shell: %.1f)" % (d.Y1 - Y_FRONT, d.Y1 - d.Y0))
    print("gap above the stand's foot: %.1f mm" % (-R_OAK - d.ZB))
    # Movement across the grain for a 4-point change in moisture content (white oak).
    for cut, k in (("quarter-sawn", .0018), ("flat-sawn", .00365)):
        print(f"{cut}: {2 * R_OAK * k * 4:.1f} mm over the full width, {30 * k * 4:.2f} mm at the slotted screws")
    print("COLLISIONS:\n" + "\n".join(bad) if bad else "no collisions")
    return not bad


def export():
    stl = dict(tolerance=.03, angularTolerance=.1)
    turn = ((0, 0, 0), (1, 0, 0))
    cq.exporters.export(oak, str(HERE / "disc_oak_1_front.step"))
    cq.exporters.export(oak.rotate(*turn, 90), str(HERE / "disc_oak_1_front.stl"), **stl)
    cq.exporters.export(carrier.rotate(*turn, 90), str(HERE / "disc_oak_2_carrier.stl"), **stl)
    doc = ezdxf.new("R2010", units=ezdxf.units.MM)
    doc.layers.add("CUT", color=1)
    doc.layers.add("WINDOW_DO_NOT_CUT", color=5)
    m = doc.modelspace()
    m.add_circle((0, 0), R_LENS, dxfattribs={"layer": "CUT"})
    m.add_lwpolyline([(-14.2, -14.2), (14.2, -14.2), (14.2, 14.2), (-14.2, 14.2)], close=True,
                     dxfattribs={"layer": "WINDOW_DO_NOT_CUT"})
    doc.saveas(HERE / "disc_oak_lens_62mm.dxf")


if __name__ == "__main__":
    if not check():
        raise SystemExit(1)
    export()
