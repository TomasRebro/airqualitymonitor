# Disc v3

[Disc v2](../disc-v2/) with a much larger display: a round opening shows a 62 mm circle of the
rectangular 4.2" [GDEY042T81-FL02](https://buy-lcd.com/products/gdey042t81-fl02). A button on
the top edge switches the display's light on. The disc is still 130 mm across, and is now
45.4 mm deep (2.4 mm more). It fits revision 3 of the [monitor board](../../pcb/) and four
18650 cells.

**It hasn't been printed or assembled yet.** The parts don't collide in the CAD model, which
was also checked against the board exported from KiCad.

![Exploded view of the disc](disc_v3_exploded.png)

![The inside without and with the display, and the button beside USB-C on the top edge](disc_v3_inside.png)

## Printed parts

| File                                                   | Part                                                           |
| ------------------------------------------------------ | -------------------------------------------------------------- |
| [`disc_1_shell.stl`](disc_1_shell.stl)                 | Outer skin, with the button and openings for the lens and USB-C |
| [`disc_2_core.stl`](disc_2_core.stl)                   | Back plate that holds all the electronics                      |
| [`disc_3_display_frame.stl`](disc_3_display_frame.stl) | Flat plate that the display is taped to                        |
| [`disc_4_sensor_clamp.stl`](disc_4_sensor_clamp.stl)   | Presses the SEN63C against the core, and supports the board's tail |
| [`disc_5_mount_ring.stl`](disc_5_mount_ring.stl)       | Twist-lock socket on the back of the core                      |
| [`disc_6_wall_plate.stl`](disc_6_wall_plate.stl)       | Wall mount that locks into the ring                            |
| [`disc_7_desk_stand.stl`](disc_7_desk_stand.stl)       | Desk stand that locks into the ring                            |

The files are already turned the right way up for printing without supports. Print either the
wall plate or the desk stand, or both. The ring and mounts are the same as for Disc v2.

The button is a thin tongue in the shell. Print the shell in a tough material such as PETG.

## Other parts

| Part      | Details                                                                               |
| --------- | ------------------------------------------------------------------------------------- |
| Display   | Good Display GDEY042T81-**FL02**, the version with a frontlight                        |
| CO2 sensor | The [SCD41 board](../../pcb/README.md#co2-sensor-board) and a 100 mm JST SH cable, sold as Qwiic or STEMMA QT |
| Batteries | 2 packs of 2 cells side by side, each at most 19 x 37.6 x 72 mm                       |
| Lens      | The same 72 mm lens as Disc v1: [`disc_lens_72mm.dxf`](../disc-v1/disc_lens_72mm.dxf). It must be clear |
| Screws    | Countersunk M3 for the shell, ring and clamp; M2 for the board (3), CO2 sensor board (2) and display frame (3, countersunk) |
| Inserts   | Four M3 heat-set inserts for the shell (4.0 mm holes)                                 |
| Foam      | 1 mm between the sensor and the core; soft 0.5 mm around the opening, behind the shell's front |

Connect all the cells in parallel only. See [Batteries](../../pcb/README.md#batteries).

## Assembly

1. Screw the mount ring to the core, from the inside.
2. Fit the sensor on its foam, then the clamp.
3. Screw the CO2 sensor board to its two posts at the right edge, with the sensor facing the core
   and the connector down.
4. Screw the main board to its posts and plug in both sensors. The CO2 cable runs below the right
   battery pack.
5. Slide in the batteries and plug them in. The display covers their connector afterwards.
6. Screw on the display frame and put thin double-sided tape on it.
7. Hold the display below the disc, facing you and the right way up, with its ribbons pointing
   up. Plug in the wide ribbon, then the narrow one in front of it.
8. Fold the display up, so its ribbons curve underneath, and press it onto the tape. The top
   edge of its glass goes 35.4 mm above the middle of the disc.
9. Glue the lens into the shell, stick the foam around the opening from the inside, and screw
   the shell on from the back.

Before step 9, switch the monitor on and check that the picture is centred in the opening.

## Good to know

- **Light:** press the rear end of the tongue next to USB-C. On the battery the light goes off
  after a minute. It needs the [custom board's firmware](../../../firmware/README.md#frontlight).
- **CO2 sensor:** it takes its air through three slots in the back, near the edge. A collar keeps
  the warm air inside the case away from it. Don't cover the slots.
- **Display position:** the display sits 0.5 mm above centre, because its lower corners would
  otherwise be too close to the shell. The firmware shifts the picture to match.
- **Tight spots:** the display's lower corners are 0.95 mm from the shell. At the bottom, the
  opening ends only 0.5 mm inside the picture area, so place the display carefully.
- **Display ribbons:** the main one is only 18.5 mm long. It folds with a radius of about
  2 mm and has at most 1.6 mm to spare. Check it with a real display before printing the core.
- **Charging, Wi-Fi:** as for [Disc v2](../disc-v2/README.md#good-to-know).

## Oak front

![Rendering of the oak front on a wall, by day and at night with the light on](disc_oak_front.jpg)

An 8 mm oak disc on a black printed carrier, which replaces the shell. With it, the disc is
132 mm across and 52 mm deep. **It hasn't been made yet**; the fit is checked only in the CAD
model.

| File                                                           | Part                                 |
| -------------------------------------------------------------- | ------------------------------------ |
| [`disc_oak_1_front_drawing.pdf`](disc_oak_1_front_drawing.pdf) | Oak front, drawing for a wood turner |
| [`disc_oak_1_front.step`](disc_oak_1_front.step)               | Oak front, for CNC (also as `.stl`)  |
| [`disc_oak_2_carrier.stl`](disc_oak_2_carrier.stl)             | Printed carrier, with the button     |
| [`disc_lens_72mm.dxf`](../disc-v1/disc_lens_72mm.dxf)          | Lens, 1.5 mm clear acrylic           |

You also need six 3 x 8 mm pan-head wood screws. Follow the steps for the
[Disc v1 oak front](../disc-v1/README.md#making-it), with these differences:

- The oak is 8 mm thick and the pilot holes are 6.2 mm deep.
- The mask on the back of the lens has a round window, 63 mm across.
- The bottom screw is 51 mm from the middle, not 48 mm.
- Tighten the top and bottom screws. Leave the four at the sides just loose enough to slide.
- For a 4-point change in moisture content, the wood moves about 1.0 mm over the full width
  if it's quarter-sawn, or 1.9 mm if it's flat-sawn.

## Source

- [`disc_v3.py`](disc_v3.py): the design, written with
  [CadQuery](https://github.com/CadQuery/cadquery). Running it exports the files again.
- [`disc_v3_assembly.step`](disc_v3_assembly.step): the whole assembly with simplified
  electronics, for CAD programs.
- [`disc_v3_oak.py`](disc_v3_oak.py): the oak front. It checks for collisions, then exports
  the files. [`disc_v3_oak_drawing.py`](disc_v3_oak_drawing.py) makes the drawing.
