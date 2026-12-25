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

## Other files

- [`disc_v1.py`](disc_v1.py): the design's source, written with
  [CadQuery](https://github.com/CadQuery/cadquery). It builds the parts but doesn't
  export them.
- [`disc_v1_assembly.step`](disc_v1_assembly.step): the whole assembly, for CAD
  programs. It includes simplified models of the electronics.
- [`disc_lens_72mm.dxf`](disc_lens_72mm.dxf): the front lens, a 72 mm disc of 1.5 mm
  acrylic, in millimetres. Cut only the circle, on the `CUT` layer. The 28.4 mm square
  marks the clear window in front of the display and must not be cut out.

## Space for the electronics

| Part           | Space in the model                           |
| -------------- | -------------------------------------------- |
| Battery packs  | 2 packs of 4 cells, each 38 x 37.6 x 72 mm   |
| Charging board | 40 x 22 x 10.5 mm                            |
| Main board     | 53.4 x 68.6 mm, with Arduino Uno screw holes |

The batteries and the charging board aren't in the [parts list](../../README.md) yet.
