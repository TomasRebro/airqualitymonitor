"""Disc v1 - printable prototype. X right (seen from front), Y to the back, Z up, origin = centre of the disc. mm
Skin (shell) is separate from the core, so the same core can later carry a metal or wooden skin."""
import cadquery as cq, math, sys
RO, Y0, Y1, T = 80.0, -21.5, 21.5, 2.4       # outer radius, front face, rear face, wall
GAP  = 0.4                                   # core <-> shell
AIR  = 7.0                                   # air gap behind the disc
PILOT, INSERT = 2.6, 4.0                     # M3 into plastic / M3 heat-set insert
RI, YF, YP = RO-T, Y0+T, Y1-T                # inner radius, inner front, front face of the core plate
RL = 36.0                                    # radius of the acrylic lens
def B(x0,x1,y0,y1,z0,z1): return cq.Workplane("XY").box(x1-x0,y1-y0,z1-z0,centered=False).translate((x0,y0,z0))
def cy(x,z,y0,y1,r): return cq.Workplane(cq.Plane((x,y0,z),(1,0,0),(0,1,0))).circle(r).extrude(y1-y0)
def csk(x,z,y,d=1,r=3.2): # countersunk M3 seen from side y, d=+1 head opens towards +y
    c=cq.Workplane(cq.Plane((x,y,z),(1,0,0),(0,-d,0))).circle(r).workplane(offset=1.8).circle(1.6).loft()
    return c.union(cy(x,z,y-6,y+6,1.7))
SH=[(46,51),(-46,51),(46,-51),(-46,-51)]     # shell screws
FP=[(22,42),(-22,42),(34,-44),(-34,-44)]     # display frame posts
CP=[(32.5,-56),(-32.5,-56)]                  # sensor clamp posts
RS=[(37.5*math.cos(math.radians(a)),37.5*math.sin(math.radians(a))) for a in (90,210,330)]  # mount ring screws
# ---------- shell ----------
def make_shell(edge='chamfer'):
    o=cy(0,0,Y0,Y1,RO); o=o.faces("<Y").edges().chamfer(3) if edge=='chamfer' else o.faces("<Y or >Y").edges().fillet(5)
    s=o.cut(cy(0,0,YF,Y1+1,RI))
    for x,z in SH: 
        s=s.union(cy(x,z,YF-.5,YP-.2,4.6).union(B(-4,4,YF-.5,YP-.2,RO-16,RO-1.5).rotate((0,0,0),(0,1,0),math.degrees(math.atan2(x,z))).cut(cy(0,0,-50,50,math.hypot(x,z)))))
        s=s.cut(cy(x,z,YP-9,YP+1,INSERT/2))
    s=s.cut(cy(0,0,Y0-1,Y0+1.6,RL+.15)).cut(cy(0,0,Y0-1,YF+1,RL-1.5))
    return s
shell=make_shell()
# ---------- core ----------
RC=RI-GAP
core=cy(0,0,YP,Y1,RC)
UNO=[(-24.16,13.97),(24.10,15.24),(-19.08,66.04),(8.86,66.04)]     # hole x, height above the USB edge
UNO=[(-x,z-34.3) for x,z in UNO]                                   # USB edge down, parts to the front
Y_PCB=15.1
for x,z in UNO: core=core.union(cy(x,z,Y_PCB,YP+.1,2.9))
YFR=-14.75                                                         # back of the display frame
for x,z in FP: core=core.union(cy(x,z,YFR,YP+.1,4.0))
ZS=-63.5; YS=YP-.8                                                 # sensor lower edge, sensor face (0.8 = pressed foam)
for x,z in CP: core=core.union(cy(x,z,YS-21.3-.4,YP+.1,3.8))
for s in (-1,1):
    a,b=sorted((s*27.3,s*28.7)); core=core.union(B(a,b,-6,YP+.1,-33,33))                 # battery fins
    for z0 in (36.4,-38.4): a,b=sorted((s*40,s*60)); core=core.union(B(a,b,-6,YP+.1,z0,z0+2))
    a,b=sorted((s*28.0,s*29.6)); core=core.union(B(a,b,8,YP+.1,ZS+3,ZS+20))              # sensor side guides
core=core.union(B(-22,22,16,YP+.1,ZS-1.8,ZS-.2)).union(B(-24,-14,12,YP+.1,-37.7,-36.2)).union(B(14,24,12,YP+.1,-37.7,-36.2))
core=core.union(B(-20.2,20.2,16.5,YP+.1,72.2,73.6)).union(B(-20.2,20.2,16.5,YP+.1,48.4,49.8))   # charger tray
IN,OUT=(-27.0,-14.0),(3.5,27.0)
for a,b in (IN,OUT): core=core.cut(B(a,b,0,40,ZS+1.6,ZS+24.0).edges("|Y").fillet(2))
core=core.cut(B(22,34,0,40,54,65).edges("|Y").fillet(2))                                   # USB-C / cable
for x in (-13,13): core=core.cut(B(x-2.2,x+2.2,0,40,46.2,48)).cut(B(x-2.2,x+2.2,0,40,73.9,75.3) if abs(x)<14 else B(0,1,90,91,0,1))
for x,z in UNO: core=core.cut(cy(x,z,0,Y_PCB+4.8,PILOT/2))
for x,z in FP: core=core.cut(cy(x,z,-30,YFR+9,PILOT/2))
for x,z in CP: core=core.cut(cy(x,z,-30,YS-21.7+9,PILOT/2))
for x,z in SH: core=core.cut(csk(x,z,Y1+.01,1))
for x,z in RS: core=core.cut(csk(x,z,YP-.01,-1))
# ---------- display frame (flat back, prints without support) ----------
fr=B(-26,26,-16.75,YFR,-22,47)
for s in (-1,1): fr=fr.union(cq.Workplane(cq.Plane((0,YFR,0),(1,0,0),(0,-1,0))).polyline([(s*15,-14),(s*26,-14),(s*28.4,-22),(s*28.4,-36.8),(s*38.5,-38.5),(s*38.5,-48.5),(s*29.5,-48.5),(s*21,-36)]).close().extrude(2.0))
AA=13.5; ZT=AA+2.4
fr=fr.union(B(-17.6,-16.2,-18.3,-16,-18,ZT+1.7)).union(B(16.2,17.6,-18.3,-16,-18,ZT+1.7)).union(B(-17.6,17.6,-18.3,-16,ZT+.25,ZT+1.7))
fr=fr.cut(B(-15,15,-30,0,-40,-20.0))
for s in (-1,1): a,b=sorted((s*11.6,s*13.6)); fr=fr.cut(B(a,b,-30,0,-2,2.6))
for x,z in FP: fr=fr.cut(csk(x,z,-16.76,-1))
# ---------- sensor clamp ----------
yc=YS-21.3-.4
clamp=B(-36.3,36.3,yc-3,yc,-60,-52).edges("|Y").fillet(3)
for x,z in CP: clamp=clamp.cut(cy(x,z,yc-9,yc+9,1.7))
# ---------- mount ring + fence (screwed to the back of the core) ----------
YW=Y1+AIR
def sector(r0,r1,y0,y1,a0,a1):
    p=[(r1*1.6*math.cos(math.radians(a0+(a1-a0)*i/8)),r1*1.6*math.sin(math.radians(a0+(a1-a0)*i/8))) for i in range(9)]
    w=cq.Workplane(cq.Plane((0,y0,0),(-1,0,0),(0,1,0))).polyline([(0,0)]+p).close().extrude(y1-y0); return w
def rev(pts): return cq.Workplane("XY").polyline(pts).close().revolve(360,(0,0,0),(0,1,0))
ring=rev([(29.5,Y1),(34,Y1),(34,YW-.3),(29.5,YW-.3)])
lug=rev([(29.6,23.6),(26.6,26.6),(26.6,YW-.3),(29.6,YW-.3)])
A3=(90,210,330)
for a in A3: ring=ring.union(lug.intersect(sector(26,30,Y1-1,YW+1,a-22,a+22)))
for x,z in RS: ring=ring.union(cy(x,z,Y1,YW-.8,4.8)).cut(cy(x,z,Y1-1,YW-1.6,PILOT/2))
ring=ring.cut(cy(0,0,Y1-1,23.2,29.5)).union(B(-6.6,-4.2,Y1,YW-.4,-75,-32.5))
stop=rev([(27.2,Y1+.3),(29.6,Y1+.3),(29.6,YW-.3),(27.2,YW-.3)])
for a in A3: ring=ring.union(stop.intersect(sector(26,30,Y1-1,YW+1,a+22,a+26)))
# ---------- bayonet plug used by both wall plate and stand ----------
def plug(yback):
    p=cy(0,0,22.0,yback,26.2)
    l=rev([(26.0,22.0),(29.1,22.0),(29.1,23.45),(26.0,26.55)])
    for a in A3: p=p.union(l.intersect(sector(26,30,Y1-1,YW+1,a-21,a+21)))
    return p
wall=plug(YW)
for x in (-15,15):   # slots allow levelling
    wall=wall.cut(cq.Workplane(cq.Plane((x,10,0),(1,0,0),(0,1,0))).slot2D(9,4.6,90).extrude(40)).cut(cq.Workplane(cq.Plane((x,10,0),(1,0,0),(0,1,0))).slot2D(13.5,9,90).extrude(YW-3.0-10))
wall=wall.cut(cy(0,0,0,YW-3,7))
ZB=-RO-2.0
stand=plug(YW+.5).union(B(-19,19,YW+.3,YW+5.3,ZB-6,0)).union(cy(0,0,YW+.3,YW+5.3,30))
foot=B(-46,46,-32,YW+5.3,ZB-6,ZB).edges("|Z").fillet(8)
stand=stand.union(foot).union(cq.Workplane("YZ",origin=(-19,0,0)).polyline([(YW+.4,ZB-.1),(YW-6,ZB-.1),(YW+.4,ZB+6.3)]).close().extrude(38))
stand=stand.cut(B(-11,11,YW-.01,YW+9,ZB+12,-36).edges("|Y").fillet(5))            # cable and air window
# ---------- real parts ----------
pcb=B(-26.7,26.7,Y_PCB-1.6,Y_PCB,-34.3,34.3)
for x,z in UNO: pcb=pcb.cut(cy(x,z,0,30,1.6))
yf=Y_PCB-1.6
hdr=B(24,26.5,yf-8.5,yf,-34.3+26.5,31.7).union(B(-26.5,-24,yf-8.5,yf,-34.3+17,31.7)).union(B(-5.5,15.6,yf-8.5,yf,25.7,34.3))
hdrw=B(-5.5,15.6,yf-7,yf-3,34.3,48.3); senw=B(-26.5,-24,yf-22.5,yf-8.5,-17.3,-6.8)
usb=B(-9.3,-.3,yf-3.3,yf,-35.3,-27)
sen=B(-27.6,27.6,YS-19.3,YS,ZS,ZS+25.6).edges("|Y").fillet(2.8).union(B(-26.4,26.4,YS-21.3,YS-19.3,ZS+1.2,ZS+24.4))
senp=B(-10.6,1.4,YS-30.3,YS-21.3,ZS+16,ZS+22)
disp=B(-15.9,15.9,-17.75,-16.9,ZT-37.32,ZT).union(B(-15.2,15.2,-18.75,-17.75,ZT-40.3,ZT-.7))
adp=B(-11,11,YFR,YFR+1.6,-20.2,20.8).union(B(-10,10,YFR+1.6,YFR+4.1,-20.2,-13)).union(B(-10.2,10.2,YFR+1.6,YFR+4.1,18.3,20.8)); adpw=B(-10.2,10.2,YFR+1.5,YFR+4.1,20.8,34.8)
packs=[B(s*48.2-19,s*48.2+19,YP-37.6,YP,-36,36) for s in (-1,1)]
chg=B(-20,20,YP-10.5,YP,50,72)
lens=cy(0,0,Y0+.1,Y0+1.6,RL)
printed=dict(shell=shell,core=core,display_frame=fr,sensor_clamp=clamp,mount_ring=ring,wall_plate=wall,desk_stand=stand)
real=dict(board=pcb,headers=hdr,wires1=hdrw,wires2=senw,usb=usb,sensor=sen,sensor_plug=senp,display=disp,adapter=adp,wires3=adpw,packL=packs[0],packR=packs[1],charger=chg,lens=lens)
