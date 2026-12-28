"""Draws disc_oak_1_front_drawing.pdf from the sizes in disc_v1_oak.py.

    uv run --with cadquery --with matplotlib disc_v1_oak_drawing.py
"""
import math
from pathlib import Path
import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as p
from matplotlib.patches import Circle, Polygon, Arc
import disc_v1_oak as o
R,T,B,E=o.R_OAK,o.T_OAK,o.BEVEL,o.EDGE; Rs,D,Rr=o.R_SEE,o.DISH,o.R_LENS+o.LIP; reb=o.T_LENS+.2
f,(a,b)=p.subplots(1,2,figsize=(16.5,8.6),gridspec_kw=dict(width_ratios=[1,1.02])); k=dict(color="k",lw=1.4)
dim=dict(arrowstyle="<->",lw=.8,color="#444")
# back view (seen from behind, so X is mirrored)
a.add_patch(Circle((0,0),R,fill=False,**k)); a.add_patch(Circle((0,0),R-B,fill=False,color="k",lw=.8)); a.add_patch(Circle((0,0),Rr,fill=False,**k)); a.add_patch(Circle((0,0),Rs,fill=False,**k))
for x,z in o.FIXED+o.SLOTTED:
    a.add_patch(Circle((x,z),1,fill=True,color="k")); a.plot([x-4,x+4],[z,z],color="k",lw=.4); a.plot([x,x],[z-4,z+4],color="k",lw=.4)
a.annotate("",(-30,71.5),(0,71.5),arrowprops=dim); a.text(-15,72.3,"30",ha="center",va="bottom",fontsize=11); a.annotate("",(0,71.5),(30,71.5),arrowprops=dim); a.text(15,72.3,"30",ha="center",va="bottom",fontsize=11)
a.annotate("",(47,0),(47,62),arrowprops=dim); a.plot([33,49],[62,62],color="#444",lw=.5); a.text(48.5,30,"62",fontsize=11,va="center"); a.annotate("",(47,-62),(47,0),arrowprops=dim); a.plot([33,49],[-62,-62],color="#444",lw=.5); a.text(48.5,-30,"62",fontsize=11,va="center")
a.plot([-86,86],[0,0],color="#999",lw=.5,ls="-."); a.plot([0,0],[-86,86],color="#999",lw=.5,ls="-.")
a.annotate("grain",(-62,24),(-62,-24),arrowprops=dict(arrowstyle="<->",lw=2,color="#a0662c"),ha="center",va="top",fontsize=12,color="#a0662c")
a.text(0,-93,f"Outside Ø {2*R:.1f}.   6 pilot holes, Ø 2, 8.2 deep, from the back",ha="center",fontsize=11); a.set_title("Back view",fontsize=14)
a.set_xlim(-92,92); a.set_ylim(-99,90)
# half section, x = radius, y = depth
q=[(Rs,T-reb-o.LIP_T),(Rs+D,0),*[(R-E+E*math.sin(i*math.pi/16),E-E*math.cos(i*math.pi/16)) for i in range(9)],(R,T-B),(R-B,T),(Rr,T),(Rr,T-reb),(Rs,T-reb)]
b.add_patch(Polygon(q,closed=True,fc="#e8c99a",hatch="//",ec="k",lw=1.4)); b.plot([0,0],[-6,17],color="#999",lw=.7,ls="-.")
def h(y,r,t,c=0):
    b.annotate("",(0,y),(r,y),arrowprops=dim); b.plot([r,r],[y-.4,c],color="#444",lw=.5); b.text(r/2,y-.35,t,ha="center",va="bottom",fontsize=11)
h(-2.2,Rs+D,f"dish at the front  Ø {2*(Rs+D):.0f}"); h(12.6,Rr,f"lens recess  Ø {2*Rr:.0f}",T); h(15.2,R-B,f"back face  Ø {2*(R-B):.1f}",T); h(-5,R,f"outside  Ø {2*R:.1f}",E)
b.annotate("",(0,6.0),(Rs,6.0),arrowprops=dim); b.text(Rs/2,5.65,f"opening  Ø {2*Rs:.0f}",ha="center",va="bottom",fontsize=11)
b.annotate("",(86,0),(86,T),arrowprops=dim); b.text(87,T/2,f"{T:.0f}",va="center",fontsize=11); b.plot([R+.5,87],[0,0],color="#444",lw=.5); b.plot([R-B+.5,87],[T,T],color="#444",lw=.5)
b.annotate(f"undercut {B:.0f} × {B:.0f}",(R-B/2+.2,T-B/2+.2),(60,18.2),arrowprops=dict(arrowstyle="->",lw=.8),fontsize=11)
b.annotate(f"recess {reb:.1f} deep",(Rs+3,T-reb+.05),(3,10.6),arrowprops=dict(arrowstyle="->",lw=.8),fontsize=11,va="center")
b.annotate(f"edge {o.LIP_T:.1f} thick",(Rs+.1,T-reb-.8),(3,8.6),arrowprops=dict(arrowstyle="->",lw=.8),fontsize=11,va="center")
b.annotate(f"round R {E:.1f}",(R-.4,.4),(57,-1.0),arrowprops=dict(arrowstyle="->",lw=.8),fontsize=11)
b.text(48,5.2,"oak",fontsize=13,ha="center",va="center",bbox=dict(fc="#e8c99a",ec="none"))
b.set_xlim(-3,92); b.set_ylim(20,-8); b.set_aspect(2.2); b.set_title("Half section, front at the top\n(depth stretched 2.2 times so it can be read)",fontsize=14)
a.set_aspect("equal"); [x.axis("off") for x in (a,b)]
f.suptitle("Disc v1 oak front.  Oak, 10 mm finished, all sizes in mm",fontsize=16); f.tight_layout()
f.savefig(Path(__file__).parent / "disc_oak_1_front_drawing.pdf")
