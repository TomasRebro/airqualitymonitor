"""Disc v2 - printable prototype for the custom monitor board and four 18650 cells.
X right (seen from the front), Y to the back, Z up, origin = centre of the disc. mm
Running this file exports the printed parts and the assembly next to it."""
import cadquery as cq, math, os
RO, Y0, Y1, T = 65.0, -21.5, 21.5, 2.4       # outer radius, front face, rear face, wall
GAP  = 0.4                                   # core <-> shell
AIR  = 7.0                                   # air gap behind the disc
PILOT, PILOT2, INSERT = 2.6, 1.7, 4.0        # M3 into plastic / M2 into plastic / M3 heat-set insert
RI, YF, YP = RO-T, Y0+T, Y1-T                # inner radius, inner front, front face of the core plate
RL = 36.0                                    # radius of the acrylic lens (same as Disc v1)
RC = RI-GAP
def B(x0,x1,y0,y1,z0,z1): return cq.Workplane("XY").box(x1-x0,y1-y0,z1-z0,centered=False).translate((x0,y0,z0))
def cy(x,z,y0,y1,r): return cq.Workplane(cq.Plane((x,y0,z),(1,0,0),(0,1,0))).circle(r).extrude(y1-y0) if y1>y0 else None
def csk(x,z,y,d=1,r=3.2): # countersunk M3 seen from side y, d=+1 head opens towards +y
    c=cq.Workplane(cq.Plane((x,y,z),(1,0,0),(0,-d,0))).circle(r).workplane(offset=1.8).circle(1.6).loft()
    return c.union(cy(x,z,y-6,y+6,1.7))
def csk2(x,z,y):          # countersunk M2 seen from the front
    c=cq.Workplane(cq.Plane((x,y,z),(1,0,0),(0,1,0))).circle(2.1).workplane(offset=1.1).circle(1.15).loft()
    return c.union(cy(x,z,y-6,y+6,1.15))
def poly(pts,y0,y1): # outline in x,z
    return cq.Workplane(cq.Plane((0,y1,0),(1,0,0),(0,-1,0))).polyline(pts).close().extrude(y1-y0)
# ---------- positions ----------
SH=[(24,52.9),(-24,52.9),(40,-38),(-40,-38)] # shell screws
CP=[(32.5,-44),(-32.5,-44)]                  # sensor clamp posts
ZS=-53.6; YS=YP-.8                           # sensor lower edge, sensor face (0.8 = pressed foam)
PX,PZ=20.0,(-26.0,46.0)                      # battery packs, 19 x 37.6 x 72 mm each: inner side, bottom and top
ZR,RR=2.0,30.0                               # mount ring centre height, outer radius
RS=[((RR+3.5)*math.cos(math.radians(a)),ZR+(RR+3.5)*math.sin(math.radians(a))) for a in (90,210,330)]
# The board sits behind the display, parts to the front: J4 and J5 at the display's ribbons, USB-C at the top edge.
BX,BZ,YB=-118.0,139.0,-10.3                  # KiCad x + BX, BZ - KiCad y, front face of the board
def kb(x,y): return (x+BX,BZ-y)
H1,H2,H4=kb(102.6,95.0),kb(133.4,148.0),kb(108.6,149.5)   # M2 holes
H3=kb(122.0,115.0)                           # the display frame's upper post goes through this hole
FP=[(16.6,-24.6),(-16.6,-24.6)]              # its lower posts
XU,YU=kb(106.0,0)[0],YB-1.66                 # USB-C axis
XB=kb(114.2,0)[0]                            # reset button
# ---------- shell ----------
def make_shell():
    s=cy(0,0,Y0,Y1,RO).faces("<Y").edges().chamfer(3).cut(cy(0,0,YF,Y1+1,RI))
    for x,z in SH:
        s=s.union(cy(x,z,YF-.5,YP-.2,4.6).union(B(-4,4,YF-.5,YP-.2,RO-9,RO-1.5).rotate((0,0,0),(0,1,0),math.degrees(math.atan2(x,z)))))
        s=s.cut(cy(x,z,YP-9,YP+1,INSERT/2))
    s=s.cut(B(XU-6.7,XU+6.7,YU-3.9,YU+3.9,50,80).edges("|Z").fillet(3.4))   # USB-C plug
    s=s.cut(cq.Workplane("XY",origin=(XB,YB-.8,50)).circle(1.0).extrude(30))  # pinhole for the reset button
    return s.cut(cy(0,0,Y0-1,Y0+1.6,RL+.15)).cut(cy(0,0,Y0-1,YF+1,RL-1.5))
shell=make_shell()
# ---------- core ----------
core=cy(0,0,YP,Y1,RC)
YFR=-14.75                                                         # back of the display frame
def post(x,z,y,r):                                                 # tall post with a cone at its foot
    return cy(x,z,y,YP+.1,r).union(cq.Workplane(cq.Plane((x,YP+.1,z),(1,0,0),(0,-1,0))).circle(r+1.6).workplane(offset=5).circle(r).loft())
YBB=YB+1.6                                                         # back of the board
for x,z in (H1,H2,H4,H3,(15.2,40)): core=core.union(post(x,z,YBB,3.1))
core=core.union(cy(*H3,YFR,YP,1.95))                               # goes through the board to the frame
for x,z in FP: core=core.union(cy(x,z,YFR,YP+.1,2.5))
core=core.union(B(-16.6,16.6,0,YP+.1,-25.2,-23.8))                 # stiffens the two lower posts
core=core.union(B(-16.3,-14.5,YBB,YP+.1,30.9,56.5)).union(B(XU-.9,XU+.9,YBB,YP+.1,42,56.5))   # behind the USB-C port
core=core.union(B(-17.6,-13.0,YB-.3,YP+.1,30.9,33.35))             # takes the push when plugging in
for x,z in CP: core=core.union(cy(x,z,YS-21.3-.4,YP+.1,3.5))
for s in (-1,1):
    a,b=sorted((s*(PX-1.6),s*(PX-.2))); core=core.union(B(a,b,-6,YP+.1,-20,30))          # battery fins
    a,b=sorted((s*29.2,s*37.5)); core=core.union(B(a,b,-6,YP+.1,PZ[1]+.4,PZ[1]+2.2))
    a,b=sorted((s*30.5,s*38)); core=core.union(B(a,b,-6,YP+.1,PZ[0]-2.4,PZ[0]-.4))
    a,b=sorted((s*28.0,s*29.6)); core=core.union(B(a,b,8,YP+.1,ZS+3,ZS+20))              # sensor side guides
core=core.union(B(-22,22,16,YP+.1,ZS-1.8,ZS-.2)).union(B(-24,-14,12,YP+.1,ZS+25.8,ZS+27.3)).union(B(14,24,12,YP+.1,ZS+25.8,ZS+27.3))
IN,OUT=(-27.0,-14.0),(3.5,27.0)
for a,b in (IN,OUT): core=core.cut(B(a,b,0,40,ZS+1.6,ZS+24.0).edges("|Y").fillet(2))
for x in (-7.5,-2.5,2.5,7.5): core=core.cut(B(x-1.3,x+1.3,0,40,42.5,57).edges("|Y").fillet(1.2))   # warm air leaves at the top
for x,z in (H1,H2,H4): core=core.cut(cy(x,z,-30,YBB+9,PILOT2/2))
for x,z in FP+[H3]: core=core.cut(cy(x,z,-30,YFR+9,PILOT2/2))
for x,z in CP: core=core.cut(cy(x,z,-30,YS-21.7+9,PILOT/2))
for x,z in SH: core=core.cut(csk(x,z,Y1+.01,1))
for x,z in RS: core=core.cut(csk(x,z,YP-.01,-1))
# ---------- display frame (flat back, prints without support) ----------
YFF=-16.75
fr=B(-18.8,18.8,YFF,YFR,-20.2,15.95).union(B(-1.4,18.8,YFF,YFR,15.9,19.2)).union(B(-.4,8.4,YFF,YFR,19,28.4))
fr=fr.union(poly([(-9,-20),(-9,-21),(-14,-27.5),(-19.3,-27.5),(-19.3,-20)],YFF,YFR)).union(poly([(14.4,-20),(14.4,-27.5),(19.3,-27.5),(19.3,-20)],YFF,YFR))
AA=13.5; ZT=AA+2.4                                                 # the active area is centred on the disc
fr=fr.union(B(-17.6,-16.2,-18.3,-16,-18,14)).union(B(16.2,17.6,-18.3,-16,-18,ZT+1.7)).union(B(-1.4,17.6,-18.3,-16,ZT+.25,ZT+1.7))
fr=fr.cut(B(-12.4,-5.4,-30,0,2.8,20))                              # sensor connector J3
for x,z in FP+[H3]: fr=fr.cut(csk2(x,z,YFF-.01))
# ---------- sensor clamp ----------
yc=YS-21.3-.4
clamp=B(-36,36,yc-3,yc,-48,-40).edges("|Y").fillet(3)
for x,z in CP: clamp=clamp.cut(cy(x,z,yc-9,yc+9,1.7))
# ---------- mount ring + fence (screwed to the back of the core) ----------
YW=Y1+AIR; D=RR-34.0                                               # D: change of radius from Disc v1
def sector(y0,y1,a0,a1):
    p=[(60*math.cos(math.radians(a0+(a1-a0)*i/8)),60*math.sin(math.radians(a0+(a1-a0)*i/8))) for i in range(9)]
    return cq.Workplane(cq.Plane((0,y0,0),(-1,0,0),(0,1,0))).polyline([(0,0)]+p).close().extrude(y1-y0)
def rev(pts): return cq.Workplane("XY").polyline([(x+D,y) for x,y in pts]).close().revolve(360,(0,0,0),(0,1,0))
ring=rev([(29.5,Y1),(34,Y1),(34,YW-.3),(29.5,YW-.3)])
lug=rev([(29.6,23.6),(26.6,26.6),(26.6,YW-.3),(29.6,YW-.3)])
stop=rev([(27.2,Y1+.3),(29.6,Y1+.3),(29.6,YW-.3),(27.2,YW-.3)])
A3=(90,210,330)
for a in A3: ring=ring.union(lug.intersect(sector(Y1-1,YW+1,a-22,a+22)))
for x,z in RS: ring=ring.union(cy(x,z-ZR,Y1,YW-.8,4.8)).cut(cy(x,z-ZR,Y1-1,YW-1.6,PILOT/2))
ring=ring.cut(cy(0,0,Y1-1,23.2,29.5+D)).union(B(-6.6,-4.2,Y1,YW-.4,-61.5-ZR,-28.5))
for a in A3: ring=ring.union(stop.intersect(sector(Y1-1,YW+1,a+22,a+26)))
ring=ring.translate((0,0,ZR))
# ---------- twist-lock plug used by both wall plate and stand ----------
def plug(yback):
    p=cy(0,0,22.0,yback,26.2+D)
    l=rev([(26.0,22.0),(29.1,22.0),(29.1,23.45),(26.0,26.55)])
    for a in A3: p=p.union(l.intersect(sector(Y1-1,YW+1,a-21,a+21)))
    return p.translate((0,0,ZR))
wall=plug(YW)
for x in (-12,12):   # slots allow levelling
    wall=wall.cut(cq.Workplane(cq.Plane((x,10,ZR),(1,0,0),(0,1,0))).slot2D(9,4.6,90).extrude(40)).cut(cq.Workplane(cq.Plane((x,10,ZR),(1,0,0),(0,1,0))).slot2D(13.5,9,90).extrude(YW-3.0-10))
wall=wall.cut(cy(0,ZR,0,YW-3,6))
ZB=-RO-2.0
stand=plug(YW+.5).union(B(-19,19,YW+.3,YW+5.3,ZB-6,ZR)).union(cy(0,ZR,YW+.3,YW+5.3,30+D))
stand=stand.union(B(-40,40,-30,YW+5.3,ZB-6,ZB).edges("|Z").fillet(8))
stand=stand.union(cq.Workplane("YZ",origin=(-19,0,0)).polyline([(YW+.4,ZB-.1),(YW-6,ZB-.1),(YW+.4,ZB+6.3)]).close().extrude(38))
stand=stand.cut(B(-11,11,YW-.01,YW+9,ZB+12,-28).edges("|Y").fillet(5))            # air window
# ---------- real parts, simplified ----------
def kbox(x0,x1,y0,y1,h): return B(x0+BX,x1+BX,YB-h,YB,BZ-y1,BZ-y0)
OUT_=[(100,80),(117.5,80),(117.5,85.6),(136,85.6),(136,160.4),(106,160.4),(106,105.5),(100,105.5)]
pcb=poly([kb(*p) for p in OUT_],YB,YBB).cut(cy(*H3,-20,0,2.15))
for x,z in (H1,H2,H4): pcb=pcb.cut(cy(x,z,-20,0,1.1))
esp=kbox(122.8,136.0,80.2,96.8,2.4)
conn=[kbox(101.5,110.5,79.55,86.9,3.3),kbox(106.55,114.15,112.05,121.95,5.5),kbox(106.5,111.5,124.6,135.4,4.25),
      kbox(109.9,125.2,154.1,160.4,2.0),kbox(127.3,133.7,154.1,160.4,2.0),kbox(112.2,116.2,79.4,82.9,1.6)]
usb=B(XU-6.2,XU+6.2,YU-3.25,YU+3.25,BZ-79.5,BZ-79.5+25).edges("|Z").fillet(3)                          # plug of the charging cable
batp=kbox(100.5,106.5,113.0,121.0,5.4); senc=kbox(100.5,106.4,125.0,135.0,4.2)   # cable plugs in J2 and J3
sen=B(-27.6,27.6,YS-19.3,YS,ZS,ZS+25.6).edges("|Y").fillet(2.8).union(B(-26.4,26.4,YS-21.3,YS-19.3,ZS+1.2,ZS+24.4))
senp=B(-10.6,1.4,YS-30.3,YS-21.3,ZS+16,ZS+22)
disp=B(-15.9,15.9,-17.75,-16.9,ZT-37.32,ZT).union(B(-15.2,15.2,-18.75,-17.75,ZT-40.3,ZT-.7))
def ribbon(x0,x1,y,z,drop): # folds from the display edge (y, z) back up into its connector
    yc_=YB-.9; r=(yc_-y)/2; zm=BZ-160.4
    w=cq.Workplane("YZ",origin=(x0,0,0)).moveTo(y,z).lineTo(y,z-drop).threePointArc((y+r,z-drop-r),(yc_,z-drop)).lineTo(yc_,zm)
    return w.lineTo(yc_-.2,zm).lineTo(yc_-.2,z-drop).threePointArc((y+r,z-drop-r+.2),(y+.2,z-drop)).lineTo(y+.2,z).close().extrude(x1-x0)
ribs=ribbon(-6.2,6.3,-17.4,ZT-37.32,.35).union(ribbon(10.2,13.7,-18.3,ZT-40.3,.1))
packs=[B(*sorted((s*PX,s*(PX+19))),YP-37.6,YP,*PZ) for s in (-1,1)]
lens=cy(0,0,Y0+.1,Y0+1.6,RL)
printed=dict(shell=shell,core=core,display_frame=fr,sensor_clamp=clamp,mount_ring=ring,wall_plate=wall,desk_stand=stand)
real=dict(board=pcb,esp32=esp,**{f"connector{i+1}":c for i,c in enumerate(conn)},battery_plug=batp,
          sensor_plug_board=senc,sensor=sen,sensor_plug=senp,display=disp,ribbons=ribs,packL=packs[0],packR=packs[1],lens=lens)
plug_=dict(usb_cable=usb)                                          # only there while charging
# ---------- export ----------
FRONT_DOWN=("shell","mount_ring","wall_plate")                      # the others print with their back down
def for_print(n):
    p=printed[n].rotate((0,0,0),(1,0,0),90 if n in FRONT_DOWN else -90); b=p.val().BoundingBox()
    return p.translate((-(b.xmin+b.xmax)/2,-(b.ymin+b.ymax)/2,-b.zmin))
if __name__=="__main__":
    here=os.path.dirname(os.path.abspath(__file__))
    for i,n in enumerate(printed,1): cq.exporters.export(for_print(n),f"{here}/disc_{i}_{n}.stl",tolerance=.05,angularTolerance=.15)
    a=cq.Assembly(name="disc_v2")
    for n,p in {**printed,**real}.items():
        if n!="desk_stand": a.add(p,name=n)
    a.export(f"{here}/disc_v2_assembly.step")
