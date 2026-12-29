"""Draws disc_oak_1_front_drawing.pdf from the sizes in disc_v3_oak.py.

    uv run --with cadquery --with matplotlib disc_v3_oak_drawing.py
"""
import math
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Polygon

import disc_v3_oak as o

R, T, BV, E = o.R_OAK, o.T_OAK, o.BEVEL, o.EDGE
RS, RD, RR, REB = o.R_SEE, o.R_SEE + o.DISH, o.R_LENS + o.LIP, o.T_LENS + .2
fig, (a, b) = plt.subplots(1, 2, figsize=(16.5, 8.8), gridspec_kw=dict(width_ratios=[1, 1.02]))
dim, thin, line = dict(arrowstyle="<->", lw=.8, color="#444"), dict(color="#444", lw=.5), dict(color="k", lw=1.4)

# Back view
for r, w in ((R, 1.4), (R - BV, .8), (RR, 1.4), (RS, 1.4)): a.add_patch(Circle((0, 0), r, fill=False, color="k", lw=w))
for x, z in o.FIXED + o.SLOTTED:
    a.add_patch(Circle((x, z), 1, color="k")); a.plot([x - 3, x + 3], [z, z], color="k", lw=.4); a.plot([x, x], [z - 3, z + 3], color="k", lw=.4)
xs, zs, zl, zt, zb = o.SLOTTED[0][0], o.SLOTTED[0][1], o.SLOTTED[2][1], o.FIXED[0][1], o.FIXED[1][1]
a.annotate("", (0, 33), (xs, 33), arrowprops=dim); a.plot([xs, xs], [zs + 3, 34], **thin); a.text(36, 34, f"{xs}", ha="center", va="bottom", fontsize=11)
a.annotate("", (xs, 0), (xs, zs), arrowprops=dim); a.text(xs - 1.5, zs / 2, f"{zs}", ha="right", va="center", fontsize=11)
a.annotate("", (xs, 0), (xs, zl), arrowprops=dim); a.text(xs - 1.5, zl / 2, f"{-zl}", ha="right", va="center", fontsize=11)
for z in (zt, zb): a.plot([-10, -3], [z, z], **thin); a.annotate("", (-9, z), (-9, 0), arrowprops=dim); a.text(-10, z * .55, f"{abs(z)}", fontsize=11, ha="right", va="center")
a.plot([-68, 68], [0, 0], color="#999", lw=.5, ls="-."); a.plot([0, 0], [-68, 68], color="#999", lw=.5, ls="-.")
a.annotate("grain", (-47, 15), (-47, -15), arrowprops=dict(arrowstyle="<->", lw=2, color="#a0662c"), ha="center", va="top", fontsize=12, color="#a0662c")
a.text(0, -74, f"Holes mirrored left to right, but NOT top to bottom.\n6 pilot holes, Ø 2, {o.PILOT_DEPTH} deep, from the back", ha="center", va="center", fontsize=11)
a.text(0, 71, "top", ha="center", fontsize=11); a.set_title("Back view", fontsize=14); a.set_xlim(-72, 72); a.set_ylim(-79, 75); a.set_aspect("equal")

# Half section: across = radius, down = depth from the front
edge = [(R - E + E * math.sin(i * math.pi / 16), E - E * math.cos(i * math.pi / 16)) for i in range(9)]
b.add_patch(Polygon([(RS, T - REB - o.LIP_T), (RD, 0), *edge, (R, T - BV), (R - BV, T), (RR, T), (RR, T - REB), (RS, T - REB)], closed=True, fc="#e8c99a", hatch="//", ec="k", lw=1.4))
b.plot([0, 0], [-5, 14], color="#999", lw=.7, ls="-.")


def across(y, r, text, start):
    b.annotate("", (0, y), (r, y), arrowprops=dim); b.plot([r, r], [y, start], **thin); b.text(r / 2, y - .25, text, ha="center", va="bottom", fontsize=11)


across(-3.8, R, f"outside  Ø {2 * R:.1f}", E); across(-1.8, RD, f"dish at the front  Ø {2 * RD:.1f}", 0)
across(4.2, RS, f"opening  Ø {2 * RS:.1f}", 4.7); across(10.2, RR, f"lens recess  Ø {2 * RR:.0f}", T); across(12.2, R - BV, f"back face  Ø {2 * (R - BV):.1f}", T)
b.annotate("", (70, 0), (70, T), arrowprops=dim); b.text(70.8, T / 2, f"{T:.0f}", va="center", fontsize=11); b.plot([R + .5, 71], [0, 0], **thin); b.plot([R - BV + .5, 71], [T, T], **thin)
note = lambda t, xy, at: b.annotate(t, xy, at, arrowprops=dict(arrowstyle="->", lw=.8), fontsize=11, va="center")
note(f"edge {o.LIP_T} thick", (RS, T - REB - .8), (2, 6.0)); note(f"recess {REB:.1f} deep", (RS + 2, T - REB + .03), (2, 7.7))
note(f"round R {E}", (R - .4, .4), (42, -.9)); note(f"undercut {BV:.0f} × {BV:.0f}", (R - BV / 2, T - BV / 2), (52, 14))
b.text(44, 4, "oak", fontsize=13, ha="center", va="center", bbox=dict(fc="#e8c99a", ec="none"))
b.set_xlim(-2, 75); b.set_ylim(15.5, -6.2); b.set_aspect(2.2); b.set_title("Half section, front at the top\n(depth stretched 2.2 times so it can be read)", fontsize=14)
for x in (a, b): x.axis("off")
fig.suptitle(f"Disc v3 oak front.  Oak, {T:.0f} mm finished, all sizes in mm", fontsize=16); fig.tight_layout()
fig.savefig(Path(__file__).parent / "disc_oak_1_front_drawing.pdf")
