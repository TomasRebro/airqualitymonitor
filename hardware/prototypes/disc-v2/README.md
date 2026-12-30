# Disc v2

A smaller disc for the [monitor board](../../pcb/) and four 18650 cells: 130 mm across and
43 mm deep, about a third less volume than [Disc v1](../disc-v1/). It hangs on a wall or
stands on a desk.

**The board has changed since.** This case fits revision 2 of the board, with the 1.54" display:
use the `hardware/pcb` folder from commit `a9090fa`. The current board fits
[Disc v3](../disc-v3/), which has the 4.2" display.

**It hasn't been printed or assembled yet.** The parts don't collide in the CAD model, which
was also checked against the board exported from KiCad.

![Exploded view of the disc](disc_v2_exploded.png)

![The inside without and with the display, and the USB-C opening on the top edge](disc_v2_inside.png)

## Printed parts

| File                                                   | Part                                                     |
| ------------------------------------------------------ | -------------------------------------------------------- |
| [`disc_1_shell.stl`](disc_1_shell.stl)                 | Outer skin, with openings for the lens, USB-C and button |
| [`disc_2_core.stl`](disc_2_core.stl)                   | Back plate that holds all the electronics                |
| [`disc_3_display_frame.stl`](disc_3_display_frame.stl) | Holds the display in front of the board                  |
| [`disc_4_sensor_clamp.stl`](disc_4_sensor_clamp.stl)   | Presses the SEN63C against the core                      |
| [`disc_5_mount_ring.stl`](disc_5_mount_ring.stl)       | Twist-lock socket on the back of the core                |
| [`disc_6_wall_plate.stl`](disc_6_wall_plate.stl)       | Wall mount that locks into the ring                      |
| [`disc_7_desk_stand.stl`](disc_7_desk_stand.stl)       | Desk stand that locks into the ring                      |

The files are already turned the right way up for printing without supports. Print either the
wall plate or the desk stand, or both. The Disc v1 mounts don't fit: this ring is smaller.

## Other parts

| Part      | Details                                                                               |
| --------- | ------------------------------------------------------------------------------------- |
| Batteries | 2 packs of 2 cells side by side, each at most 19 x 37.6 x 72 mm                       |
| Lens      | The same 72 mm lens as Disc v1: [`disc_lens_72mm.dxf`](../disc-v1/disc_lens_72mm.dxf) |
| Screws    | Countersunk M3 for the shell, ring and clamp; M2 for the board (3) and display frame (3, countersunk) |
| Inserts   | Four M3 heat-set inserts for the shell (4.0 mm holes)                                 |
| Foam      | 1 mm, between the sensor and the core                                                 |

Connect all the cells in parallel only. See [Batteries](../../pcb/README.md#batteries).

## Assembly

1. Screw the mount ring to the core, from the inside.
2. Fit the sensor on its foam, then the clamp.
3. Screw the board to its posts and plug in the sensor.
4. Plug the display's two ribbons into the board, with the display folded out.
5. Slide the frame down between the display and the board, stick the display to it with thin
   double-sided tape, and screw the frame down.
6. Slide in the batteries and plug them in last.
7. Glue the lens into the shell and screw the shell on from the back.

## Good to know

- **Charging:** plug the cable straight into the board through the top edge, also while the
  disc hangs on the wall. The opening takes a plug up to about 12.4 x 6.5 mm.
- **Reset button:** press it with a 1 mm paperclip through the small hole next to USB-C.
- **Wi-Fi:** the antenna is at the top, about 8 mm from the corner of the right battery pack.
  Espressif recommends more space, so test the range early.
- **Display ribbons:** they are short and set where the board sits behind the display. Check
  that they reach before printing the core.

## Oak front

![Rendering of the oak front on a wall](disc_oak_front.jpg)

An 8 mm oak disc on a black printed carrier, which replaces the shell. With it, the disc is
132 mm across and 50 mm deep. **It hasn't been made yet**; the fit is checked only in the CAD
model.

| File                                                           | Part                                 |
| -------------------------------------------------------------- | ------------------------------------ |
| [`disc_oak_1_front_drawing.pdf`](disc_oak_1_front_drawing.pdf) | Oak front, drawing for a wood turner |
| [`disc_oak_1_front.step`](disc_oak_1_front.step)               | Oak front, for CNC (also as `.stl`)  |
| [`disc_oak_2_carrier.stl`](disc_oak_2_carrier.stl)             | Printed carrier                      |
| [`disc_oak_lens_56mm.dxf`](disc_oak_lens_56mm.dxf)             | Lens, 1.5 mm acrylic                 |

You also need six 3 x 8 mm pan-head wood screws. Follow the steps for the
[Disc v1 oak front](../disc-v1/README.md#making-it), with these differences:

- The oak is 8 mm thick and the pilot holes are 6.2 mm deep.
- Tighten the top and bottom screws. Leave the four at the sides just loose enough to slide.
- For a 4-point change in moisture content, the wood moves about 1.0 mm over the full width
  if it's quarter-sawn, or 1.9 mm if it's flat-sawn.

## Source

- [`disc_v2.py`](disc_v2.py): the design, written with
  [CadQuery](https://github.com/CadQuery/cadquery). Running it exports the files again.
- [`disc_v2_assembly.step`](disc_v2_assembly.step): the whole assembly with simplified
  electronics, for CAD programs.
- [`disc_v2_oak.py`](disc_v2_oak.py): the oak front. It checks for collisions, then exports
  the files. [`disc_v2_oak_drawing.py`](disc_v2_oak_drawing.py) makes the drawing.
