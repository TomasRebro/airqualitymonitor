"""Disc v3 - printable prototype for the 4.2 inch GDEY042T81-FL02 display, the custom monitor board (r3) and four
18650 cells. A round opening shows a 62 mm circle of the rectangular display.
X right (seen from the front), Y to the back, Z up, origin = centre of the disc. mm
Running this file exports the printed parts and the assembly next to it."""
import cadquery as cq, math, os
RO, Y0, Y1, T = 65.0, -23.9, 21.5, 2.4       # outer radius, front face, rear face, wall
GAP  = 0.4                                   # core <-> shell
AIR  = 7.0                                   # air gap behind the disc
PILOT, PILOT2, INSERT = 2.6, 1.7, 4.0        # M3 into plastic / M2 into plastic / M3 heat-set insert
RI, YF, YP = RO-T, Y0+T, Y1-T                # inner radius, inner front, front face of the core plate
RL = 36.0                                    # radius of the acrylic lens (same as Disc v1 and v2)
R_SEE = 30.8                                 # visible radius: 0.5 mm inside the picture at the bottom, 1.5 mm at the top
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
SH=[(24,52.9),(-24,52.9),(34,-46.6),(-34,-46.6)]   # shell screws, clear of the display's corners
CP=[(32.5,-36.5),(-32.5,-36.5)]              # sensor clamp posts
XS,ZS=.6,-53.6; YS=YP-.8                     # sensor centre (clear of the light ribbon), sensor lower edge, sensor face (0.8 = pressed foam)
PX,PZ=20.0,(-26.0,46.0)                      # battery packs, 19 x 37.6 x 72 mm each: inner side, bottom and top
ZR,RR=2.0,30.0                               # mount ring centre height, outer radius
RS=[((RR+3.5)*math.cos(math.radians(a)),ZR+(RR+3.5)*math.sin(math.radians(a))) for a in (90,210,330)]
# The board sits behind the display, parts to the front: J4 and J5 at the display's ribbons, USB-C at the top edge.
BX,BZ,YB=-118.0,139.0,-10.3                  # KiCad x + BX, BZ - KiCad y, front face of the board
def kb(x,y): return (x+BX,BZ-y)
H1,H2,H4=kb(102.6,95.0),kb(133.4,148.0),kb(108.6,149.5)   # M2 holes
H3=kb(122.0,115.0)                           # the display frame's upper post goes through this hole
FP=[(16.6,-24.6),(-15.4,-6.0)]               # its other posts
# CO2 sensor board, beside the right battery pack: away from the charger's warmth, sensor facing the gap behind the disc
CX,CZ,YC=50.0,2.0,YP-6.9                     # centre of the 16 x 28 mm board, and its face with the parts
def kc(x,y): return (CX-(x-108),CZ-(y-114))  # KiCad position on that board -> x, z (it is seen from behind)
CH=[kc(102.4,117.5),kc(113.6,117.5)]         # its M2 holes
CS=kc(108,107)                               # the SCD41
XU,YU=kb(106.0,0)[0],YB-1.66                 # USB-C axis
XB,YBT,ZBT=kb(114.2,0)[0],YB-.8,kb(0,79.0)[1]   # button: axis, and the tip of its plunger
# ---------- display: Good Display GDEY042T81-FL02, from the drawing on page 7 of its specification (rev 1.0) ----------
PW,PH,PT=91.0,77.0,2.02                      # e-paper glass; thickness of the whole stack
AW,AH,AT=84.8,63.6,3.1                       # active area, and its distance from the glass's top edge
Y_P=-19.1                                    # back of the display
PZ1=AH/2+AT+.5; PZ0=PZ1-PH                   # top and bottom of the glass. Centring the picture would put the lower corners
ZA=PZ1-AT-AH/2                               # too close to the shell, so it sits 0.5 mm (ZA) high
Y_F=Y_P-PT                                   # front of the display; 0.38 mm of foam is left between it and the shell
def layer(w,h,right,top,y0,y1): return B(PW/2-right-w,PW/2-right,y0,y1,PZ1-top-h,PZ1-top)
disp=layer(PW,PH,0,0,Y_P-1.2,Y_P).union(layer(90.2,74.8,.4,.4,Y_P-1.77,Y_P-1.2)).union(layer(89.0,70.3,.76,.8,Y_F,Y_P-1.77))
RIB_M=(16.8-PW/2,16.8+12.5-PW/2,18.5)        # main ribbon's tip: left, right, length below the glass
RIB_BAR=(16.8-PW/2,53.5-PW/2,3.1,11.0)       # its wide part: left, right, start and end below the glass
RIB_L=(31.66-PW/2,31.66+3.5-PW/2,33.47)      # light ribbon
# ---------- shell ----------
def make_shell():
    s=cy(0,0,Y0,Y1,RO).faces("<Y").edges().chamfer(3).cut(cy(0,0,YF,Y1+1,RI))
    for x,z in SH:
        s=s.union(cy(x,z,YF-.5,YP-.2,4.6).union(B(-4,4,YF-.5,YP-.2,RO-9,RO-1.5).rotate((0,0,0),(0,1,0),math.degrees(math.atan2(x,z)))))
        s=s.cut(cy(x,z,YP-9,YP+1,INSERT/2))
    s=s.cut(B(XU-6.7,XU+6.7,YU-3.9,YU+3.9,50,80).edges("|Z").fillet(3.4))   # USB-C plug
    s=button(s)
    return s.cut(cy(0,0,Y0-1,Y0+1.6,RL+.15)).cut(cy(0,0,Y0-1,YF+1,R_SEE))
def button(s):
    """A springy tongue in the top edge. Pressing its rear end pushes a nub onto the board's button. It grows out of the
    front, so it prints upright. The nub reaches sideways because USB-C is right next to the button."""
    x0,x1,y0,y1,g=-3.0,6.5,-19.5,3.0,.5      # tongue, and the slit around it
    zone=lambda a,b,c,e,z0=50,z1=80: B(a,b,c,e,z0,z1)
    strip=lambda r,a,b: cy(0,0,a,b,RO).cut(cy(0,0,a-1,b+1,r)).intersect(zone(x0,x1,a-1,b+1))
    tongue=strip(RO-1.2,y0-.6,y1).union(strip(RO-2.2,y1-9.5,y1))                              # thin where it bends
    tongue=tongue.union(zone(x0,x0+1.5,YBT-1.3,YBT+1.3,ZBT+.3,RO-.8)).union(zone(XB-1.2,x0+.5,YBT-1.3,YBT+1.3,ZBT+.3,ZBT+2.0))
    dish=cq.Workplane("XY",origin=(0,0,0)).sphere(11.2).rotate((0,0,0),(1,0,0),90).translate(((x0+x1)/2,y1-5.5,RO+10.35))                   # shallow dip for the finger
    return s.cut(zone(x0-g,x1+g,y0,y1+g)).union(tongue.cut(dish))
shell=make_shell()
# ---------- core ----------
core=cy(0,0,YP,Y1,RC)
YFR=Y_P+2.0                                                        # back of the display frame
def post(x,z,y,r):                                                 # tall post with a cone at its foot
    return cy(x,z,y,YP+.1,r).union(cq.Workplane(cq.Plane((x,YP+.1,z),(1,0,0),(0,-1,0))).circle(r+1.6).workplane(offset=5).circle(r).loft())
YBB=YB+1.6                                                         # back of the board
for x,z in (H1,H2,H4,H3,(15.2,40)): core=core.union(post(x,z,YBB,3.1))
core=core.union(cy(*H3,YFR,YP,1.95))                               # goes through the board to the frame
for x,z in FP: core=core.union(cy(x,z,YFR,YP+.1,2.5))
core=core.union(B(6,16.6,0,YP+.1,-25.2,-23.8)).union(B(-20,-15.4,-6,YP+.1,-6.7,-5.3))   # stiffen two of the posts
core=core.union(B(-16.3,-14.5,YBB,YP+.1,30.9,56.5)).union(B(XU-.9,XU+.9,YBB,YP+.1,42,56.5))   # behind the USB-C port
core=core.union(B(-17.6,-13.0,YB-.3,YP+.1,30.9,33.35))             # takes the push when plugging in
for x,z in CP: core=core.union(cy(x,z,YS-21.3-.4,YP+.1,3.5))
for s in (-1,1):
    a,b=sorted((s*(PX-1.6),s*(PX-.2))); core=core.union(B(a,b,-6,YP+.1,-20,30))          # battery fins
    a,b=sorted((s*29.2,s*37.5)); core=core.union(B(a,b,-6,YP+.1,PZ[1]+.4,PZ[1]+2.2))
    a,b=sorted((s*30.5,s*38)); core=core.union(B(a,b,-6,YP+.1,PZ[0]-2.4,PZ[0]-.4))
    a,b=sorted((XS+s*27.9,s*28.8+XS*.8)); core=core.union(B(a,b,8,YP+.1,ZS+3,ZS+20))              # sensor side guides
core=core.union(B(-22,22,16,YP+.1,ZS-1.8,ZS-.2)).union(B(-24,-14,12,YP+.1,ZS+25.8,ZS+27.3)).union(B(14,24,12,YP+.1,ZS+25.8,ZS+27.3))
IN,OUT=(-27.0,-14.0),(3.5,27.0)
for a,b in (IN,OUT): core=core.cut(B(a,b,0,40,ZS+1.6,ZS+24.0).edges("|Y").fillet(2))
for x in (-7.5,-2.5,2.5,7.5): core=core.cut(B(x-1.3,x+1.3,0,40,42.5,57).edges("|Y").fillet(1.2))   # warm air leaves at the top
# CO2 sensor: a collar keeps the air inside the case away from it, slots let the room's air in from behind
core=core.union(B(CS[0]-7,CS[0]+7,YC+.1,YP+.1,CS[1]-7,CS[1]+7))
for x,z in CH: core=core.union(cy(x,z,YC,YP+.1,2.4))
core=core.cut(B(CS[0]-5.6,CS[0]+5.6,0,YP,CS[1]-5.6,CS[1]+5.6))
for i in (-1,0,1): core=core.cut(B(CS[0]+i*3.4-1,CS[0]+i*3.4+1,0,40,CS[1]-4.5,CS[1]+4.5).edges("|Y").fillet(.9))
for x,z in CH: core=core.cut(cy(x,z,-30,YC+6.4,PILOT2/2))
for x,z in (H1,H2,H4): core=core.cut(cy(x,z,-30,YBB+9,PILOT2/2))
for x,z in FP+[H3]: core=core.cut(cy(x,z,-30,YFR+9,PILOT2/2))
for x,z in CP: core=core.cut(cy(x,z,-30,YS-21.7+9,PILOT/2))
for x,z in SH: core=core.cut(csk(x,z,Y1+.01,1))
for x,z in RS: core=core.cut(csk(x,z,YP-.01,-1))
# ---------- display frame (flat back, prints without support) ----------
YFF=Y_P                                                            # the display is taped to its flat front
fr=B(-19.2,19.2,YFF,YFR,-15.5,33).union(B(-6,19.2,YFF,YFR,-39,-15)).edges("|Y").fillet(1.5)   # open at the ribbon sockets
fr=fr.cut(B(-12.4,-5.4,-30,0,2.8,15).edges("|Y").fillet(1)).cut(B(7,16,-30,0,-20,18).edges("|Y").fillet(2))   # J3's plug; less plastic
for x,z in FP+[H3]: fr=fr.cut(csk2(x,z,YFF-.01))
# ---------- sensor clamp ----------
yc=YS-21.3-.4
clamp=B(-36,36,yc-3,yc,-48,-40).union(B(28.6,36,yc-3,yc,-48,-32.5)).union(B(-36,-28.6,yc-3,yc,-48,-32.5)).edges("|Y").fillet(1.6)
clamp=clamp.cut(cy(34,-46.6,yc-9,yc+9,4.9)).cut(cy(-34,-46.6,yc-9,yc+9,4.9))          # room for the shell's screw bosses
clamp=clamp.union(B(-30,-14,YB+1.65,yc-2.9,-43,-38.2)).union(B(-30,-14,yc-3,yc,-43,-38.2))   # carries the board's tail while plugging in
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
OUT_=[(100,80),(117.5,80),(117.5,85.6),(136,85.6),(136,160.6),(131.6,160.6),(131.6,164.8),(128,168.4),(106.8,168.4),(106.8,178.0),
      (86.3,178.0),(86.3,166.2),(98.6,166.2),(101.1,163.7),(101.1,155.6),(106,150.7),(106,105.5),(100,105.5)]
pcb=poly([kb(*p) for p in OUT_],YB,YBB).cut(cy(*H3,-20,0,2.15))
for x,z in (H1,H2,H4): pcb=pcb.cut(cy(x,z,-20,0,1.1))
esp=kbox(122.8,136.0,80.2,96.8,2.4)
conn=[kbox(101.5,110.5,79.55,86.9,3.3),kbox(106.55,114.15,112.05,121.95,5.5),kbox(106.5,111.5,124.6,135.4,4.25),
      kbox(88.0,103.1,172.1,177.7,2.0),kbox(102.9,109.0,159.5,165.1,2.0),kbox(112.2,116.2,79.4,82.9,1.6),kbox(130.4,134.4,156.0,160.0,2.0),kbox(118.4,124.6,162.95,167.75,2.95)]
usb=B(XU-6.2,XU+6.2,YU-3.25,YU+3.25,BZ-79.5,BZ-79.5+25).edges("|Z").fillet(3)                          # plug of the charging cable
batp=kbox(100.5,106.5,113.0,121.0,5.4); senc=kbox(100.5,106.4,125.0,135.0,4.2)   # cable plugs in J2 and J3
sen=B(XS-27.6,XS+27.6,YS-19.3,YS,ZS,ZS+25.6).edges("|Y").fillet(2.8).union(B(XS-26.4,XS+26.4,YS-21.3,YS-19.3,ZS+1.2,ZS+24.4))
senp=B(XS-10.6,XS+1.4,YS-30.3,YS-21.3,ZS+16,ZS+22)
# CO2 sensor board and its cable, from J6 at the bottom of the main board around the battery pack
co2b=B(CX-8,CX+8,YC-1.6,YC,CZ-14,CZ+14).edges("|Y").fillet(1)
for x,z in CH: co2b=co2b.cut(cy(x,z,0,20,1.1))
co2s=B(CS[0]-5.05,CS[0]+5.05,YC,YC+.8,CS[1]-5.05,CS[1]+5.05).union(B(CS[0]-4.25,CS[0]+4.25,YC+.8,YC+6.3,CS[1]-4.25,CS[1]+4.25).edges("|Y").fillet(1.2))
def cbox(x0,x1,y0,y1,h): a,b=kc(x1,y1),kc(x0,y0); return B(a[0],b[0],YC,YC+h,a[1],b[1])
co2j=cbox(104.9,111.1,122.5,127.3,2.95); co2p=cbox(105.6,110.4,127.3,129.6,2.7)
co2q=kbox(119.1,123.9,167.75,170.0,2.7)
CAB=[(121.5+BX,YB-1.4,BZ-170.0),(121.5+BX+3.4,YB-1.4,-34.3),(24,YB-1.2,-32.6),(39,YB+1.2,-29.6),(47,-1.0,-24.6),(CX,9.0,-19.8),(CX,YC+1.3,-16.6),(CX,YC+1.3,kc(0,129.6)[1])]
wire=cq.Wire.assembleEdges([cq.Edge.makeSpline([cq.Vector(*p) for p in CAB[:-1]],tangents=[cq.Vector(0,0,-1),cq.Vector(0,0,1)]),cq.Edge.makeLine(cq.Vector(*CAB[-2]),cq.Vector(*CAB[-1]))])
CABLE=wire.Length()+2*5                      # with what is inside the plugs
cable=cq.Workplane(cq.Plane(CAB[0],(1,0,0),(0,0,-1))).circle(1.1).sweep(cq.Workplane("XY").add(wire),transition="round")
def ribbon(x0,x1,length,yg,ky,yc_): # leaves the glass at yg, folds behind the display and goes up into its connector (KiCad y = ky)
    tip=BZ-ky-.6; rise=tip-PZ0; f=yc_-yg            # tip: where it stops inside the connector
    w=length-rise                                               # what is left for going down, across and up again
    # down a, quarter turn r, straight across, quarter turn r, up: length = 2a + rise + 2r + (f-2r) + (pi-2)r
    drop=lambda r:(w-(f-2*r)-math.pi*r)/2
    rad=max((r/10 for r in range(15,26) if drop(r/10)>=.4),default=0); assert rad>=2,"the ribbon is too short for a gentle fold"
    a=drop(rad)
    o=[(yg,PZ0),(yg,PZ0-a)]+[(yg+rad-rad*math.cos(t),PZ0-a-rad*math.sin(t)) for t in [math.pi/2*i/8 for i in range(1,9)]]
    o+=[(yc_-rad+rad*math.sin(t),PZ0-a-rad*math.cos(t)) for t in [math.pi/2*i/8 for i in range(0,9)]]+[(yc_,tip)]
    q=[]
    for i,p in enumerate(o):                                    # 0.2 mm thick, on the outside of the fold
        u=o[max(i-1,0)]; v=o[min(i+1,len(o)-1)]; dx,dz=v[0]-u[0],v[1]-u[1]; L=math.hypot(dx,dz); q.append((p[0]+dz/L*.2,p[1]-dx/L*.2))
    return cq.Workplane("YZ",origin=(x0,0,0)).polyline(o+q[::-1]).close().extrude(x1-x0),a+rad
KJ4,KJ5=173.3,160.7                                             # J4 and J5 on the board
RIB_YG=(Y_P-.6,Y_P-1.4)                                         # where the ribbons leave the display
rib_m,DROP_M=ribbon(RIB_M[0],RIB_M[1],RIB_M[2],RIB_YG[0],KJ4,YB-.9)
rib_l,DROP_L=ribbon(RIB_L[0],RIB_L[1],RIB_L[2],RIB_YG[1],KJ5,YB-.6)   # around the outside of the main ribbon
bar=ribbon(RIB_BAR[0],RIB_BAR[1],RIB_M[2],RIB_YG[0],KJ4,YB-.9)[0].intersect(B(-50,50,-40,20,-60,PZ0-DROP_M+3.5))   # the wide part lies in the fold
packs=[B(*sorted((s*PX,s*(PX+19))),YP-37.6,YP,*PZ) for s in (-1,1)]
lens=cy(0,0,Y0+.1,Y0+1.6,RL)
printed=dict(shell=shell,core=core,display_frame=fr,sensor_clamp=clamp,mount_ring=ring,wall_plate=wall,desk_stand=stand)
real=dict(board=pcb,esp32=esp,**{f"connector{i+1}":c for i,c in enumerate(conn)},battery_plug=batp,
          sensor_plug_board=senc,sensor=sen,sensor_plug=senp,display=disp,ribbon=rib_m,ribbon_fold=bar,light_ribbon=rib_l,co2_board=co2b,co2_sensor=co2s,co2_connector=co2j,co2_plug=co2p,co2_plug_board=co2q,co2_cable=cable,packL=packs[0],packR=packs[1],lens=lens)
plug_=dict(usb_cable=usb)                                          # only there while charging
# ---------- export ----------
FRONT_DOWN=("shell","mount_ring","wall_plate")                      # the others print with their back down
def for_print(n):
    p=printed[n].rotate((0,0,0),(1,0,0),90 if n in FRONT_DOWN else -90); b=p.val().BoundingBox()
    return p.translate((-(b.xmin+b.xmax)/2,-(b.ymin+b.ymax)/2,-b.zmin))
if __name__=="__main__":
    here=os.path.dirname(os.path.abspath(__file__))
    for i,n in enumerate(printed,1): cq.exporters.export(for_print(n),f"{here}/disc_{i}_{n}.stl",tolerance=.05,angularTolerance=.15)
    a=cq.Assembly(name="disc_v3")
    for n,p in {**printed,**real}.items():
        if n!="desk_stand": a.add(p,name=n)
    a.export(f"{here}/disc_v3_assembly.step")
