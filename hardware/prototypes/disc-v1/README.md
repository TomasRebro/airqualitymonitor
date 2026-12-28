# Disc v1

The first enclosure prototype: a 160 mm disc, 43 mm deep, that hangs on a wall or
stands on a desk.

![Exploded view of the disc](disc_v1_exploded.png)

## Printed parts

| File                                                     | Part                                      |
| -------------------------------------------------------- | ----------------------------------------- |
| [`disc_1_shell.stl`](disc_1_shell.stl)                   | Outer skin, with a recess for the lens    |
| [`disc_2_core.stl`](disc_2_core.stl)                     | Back plate that holds all the electronics |
| [`disc_3_display_frame.stl`](disc_3_display_frame.stl)   | Holds the display and its adapter         |
| [`disc_4_sensor_clamp.stl`](disc_4_sensor_clamp.stl)     | Presses the SEN63C against the core       |
| [`disc_5_mount_ring.stl`](disc_5_mount_ring.stl)         | Twist-lock socket on the back of the core |
| [`disc_6_wall_plate.stl`](disc_6_wall_plate.stl)         | Wall mount that locks into the ring       |
| [`disc_7_desk_stand.stl`](disc_7_desk_stand.stl)         | Desk stand that locks into the ring       |

Print either the wall plate or the desk stand, or both to switch between them.

The parts are held together with M3 countersunk screws. The shell takes four M3
heat-set inserts (4.0 mm holes); the other screws go straight into the plastic
(2.6 mm holes).

## Oak front

An alternative to the printed shell, on the same core. **It hasn't been made yet**: the
fit is checked only in the 3D model.

![Rendering of the oak front on a wall](disc_oak_front.jpg)

The black centre is 45 mm wide instead of 72 mm, in a turned dish, so the same screen
looks larger. The disc is 162.4 mm wide and 51.8 mm deep, 8.8 mm deeper than with the
printed shell. The battery packs set the width: they reach 76 mm from the centre.

| File                                                               | Part                                        |
| ------------------------------------------------------------------ | ------------------------------------------- |
| [`disc_oak_1_front_drawing.pdf`](disc_oak_1_front_drawing.pdf)     | Oak front, drawing for a wood turner        |
| [`disc_oak_1_front.step`](disc_oak_1_front.step)                   | Oak front, for CNC (also as `.stl`)         |
| [`disc_oak_2_carrier.stl`](disc_oak_2_carrier.stl)                 | Printed ring that replaces the shell, black |
| [`disc_oak_lens_62mm.dxf`](disc_oak_lens_62mm.dxf)                 | Lens, 1.5 mm acrylic                        |

You also need six 3 x 10 mm pan-head wood screws and four M3 heat-set inserts.

### Making it

1. Print the front from `disc_oak_1_front.stl` first and assemble it, to check the fit
   before cutting oak.
2. Use dry, quarter-sawn oak, with the grain running vertically. Let it settle indoors
   before cutting it to 10 mm.
3. Turn or mill the front, then drill the six 2 mm pilot holes 8.2 mm deep, from the back.
   Only 1.8 mm of oak is left in front of them, so use a depth stop.
4. Finish the front, back and edges equally. Sealing only one side makes the disc cup.
5. Print the carrier with its front face down and fit the inserts.
6. Mask the back of the lens black, except for the 28.4 mm square. Stick it to the carrier
   with thin double-sided tape around its edge, never to the oak.
7. Screw the oak on from inside the carrier. Tighten the two middle screws, and leave the
   four outer ones just loose enough to slide in their slots.

Oak swells and shrinks across the grain. For a 4-point change in moisture content, expect
about 1.2 mm over the full width if it's quarter-sawn, or 2.4 mm if it's flat-sawn. The
slots, the 1 mm of room around the lens and the overhanging edge allow for that.

## Other files

- [`disc_v1.py`](disc_v1.py): the design's source, written with
  [CadQuery](https://github.com/CadQuery/cadquery). It builds the parts but doesn't
  export them.
- [`disc_v1_assembly.step`](disc_v1_assembly.step): the whole assembly, for CAD
  programs. It includes simplified models of the electronics.
- [`disc_lens_72mm.dxf`](disc_lens_72mm.dxf): the front lens, a 72 mm disc of 1.5 mm
  acrylic, in millimetres. Cut only the circle, on the `CUT` layer. The 28.4 mm square
  marks the clear window in front of the display and must not be cut out.

- [`disc_v1_oak.py`](disc_v1_oak.py): the oak front's source. It checks for collisions,
  then exports the files. [`disc_v1_oak_drawing.py`](disc_v1_oak_drawing.py) makes the
  drawing.

## Space for the electronics

| Part           | Space in the model                           |
| -------------- | -------------------------------------------- |
| Battery packs  | 2 packs of 4 cells, each 38 x 37.6 x 72 mm   |
| Charging board | 40 x 22 x 10.5 mm                            |
| Main board     | 53.4 x 68.6 mm, with Arduino Uno screw holes |

The batteries and the charging board aren't in the [parts list](../../README.md) yet.
