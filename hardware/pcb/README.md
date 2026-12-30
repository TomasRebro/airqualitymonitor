# Circuit board

One 49.7 x 98 mm board for the whole monitor, made in KiCad 10. It replaces the
ready-made ESP32 board, the display adapter and a separate charger. This is revision 3, for
the 4.2" display and the [Disc v3](../prototypes/disc-v3/) case: USB-C, the button and the
antenna at the top edge, and a tail at the bottom left that reaches the display's short ribbon.

| Top | Bottom |
| :---: | :---: |
| <img src="monitor-top.png" width="300" alt="Top of the board: USB-C, battery and sensor connectors, charger, ESP32-C6, display and frontlight connectors, and button"> | <img src="monitor-bottom.png" width="300" alt="Bottom of the board with the connector labels"> |

- **USB-C**: charges the batteries, flashes the firmware, shows logs and debugs.
- **Charger**: BQ24074 for 18650 cells in parallel, with battery protection.
- **Processor**: ESP32-C6-MINI-1, with a TPS63031 3.3 V supply.
- **Connectors**: SEN63C sensor, SCD41 sensor board, GDEY042T81-FL02 display, its frontlight,
  and battery.
- **Frontlight**: its own 21 V driver (TPS61165), dimmed by the firmware, off by default.
- **One button**: switches the frontlight, and
  [turns the monitor off and on](../../firmware/README.md#turning-off-and-on). Also for recovery.

See the [schematic](monitor-schematic.pdf), or open `monitor.kicad_pro` in KiCad.

The ESP32-C6, the charger chip and the battery connector show as bare pads because KiCad
has no 3D model for them. The antenna end of the ESP32-C6 sticks out about 5 mm past the
board, next to the button.

**This board has not been built or tested yet.** It passes KiCad's electrical and design
rule checks. Order a small batch, and test one board on a single protected cell before
connecting a large battery pack.

## Pins

The ESP32-C6 has USB serial and JTAG built in, so the one USB-C port charges, flashes, shows
logs and debugs. The firmware's [`monitor`](../../firmware/README.md#boards-and-displays) build
uses these pins. It compiles, but hasn't been tested on the board yet:

| GPIO   | Signal     | Notes                                                    |
| ------ | ---------- | -------------------------------------------------------- |
| 0      | VBAT_ADC   | Half the battery voltage                                 |
| 1      | USB_PG_N   | Low when USB power is present                            |
| 2, 9   | BUTTON     | Low when pressed; the firmware switches the frontlight   |
| 3      | SEN_EN_N   | Low switches the SEN63C on; off by default               |
| 4, 5   | CO2 SDA, SCL | SCD41; its pull-ups are on the sensor board            |
| 6, 7   | SDA, SCL   | SEN63C; 4.7 kohm pull-ups, off together with the sensor  |
| 12, 13 | USB D-, D+ |                                                          |
| 14     | FAST_CHG   | High charges at 0.9 A; low (default) stays within 0.5 A  |
| 15     | FRONTLIGHT | High turns the frontlight on; PWM above 6.5 kHz dims it  |
| 18     | BUSY       | Display                                                  |
| 19     | RES        | Display                                                  |
| 20     | D/C        | Display                                                  |
| 21     | CS         | Display                                                  |
| 22     | SCK        | Display                                                  |
| 23     | SDI        | Display                                                  |

- GPIO 0 to 7 work in deep sleep, so the button and USB power can wake the chip.
- A factory reset is up to the firmware, and isn't written yet. Holding the button for 10
  seconds already turns the monitor off.
- The USB port disappears in deep sleep, so the firmware should stay awake while USB_PG_N
  is low.
- Holding the button while power is applied starts the chip's download mode, which
  recovers a board that no longer flashes. With a battery connected, unplug it first, or
  hold the button and briefly short the TP1 pad to ground.
- Only set FAST_CHG high on a wall charger. A computer's port may allow just 0.5 A.

## CO2 sensor board

The SCD41 has its own small board, 16 x 28 mm, in [`co2-sensor/`](co2-sensor/). It measures CO2
with far less power than the SEN63C, which can then stay off most of the time. See
[Saving the batteries](../../firmware/README.md#saving-the-batteries).

| Front, with the sensor | Back |
| :---: | :---: |
| <img src="co2-sensor/co2-sensor-top.png" width="200" alt="Front of the sensor board: SCD41, 3.0 V regulator and cable connector"> | <img src="co2-sensor/co2-sensor-bottom.png" width="200" alt="Back of the sensor board with labels"> |

- It is separate so that the sensor sits at an opening in the case, away from the charger's heat.
- Its own 3.0 V regulator (TLV75530) keeps the supply quiet, as the SCD41's datasheet recommends.
- It connects to J6 with a 4-wire JST SH cable, 100 mm long, with the same wiring at both ends.
  These are sold as Qwiic or STEMMA QT cables.
- A ready-made SCD41 module with a Qwiic connector also works, but doesn't fit the case's posts.
- See its [schematic](co2-sensor/co2-sensor-schematic.pdf). It hasn't been built yet either. It
  passes the same checks as the main board.

## Batteries

**Connect 18650 cells in parallel only (3.7 V), never in series.**

- Charge the cells to the same voltage before joining them in parallel.
- Fit a fuse in the lead of each pack.
- Check the polarity against the `+` and `-` on the back of the board. Ready-made
  JST PH leads come in both polarities, and there is no reverse protection.
- After first connecting a battery, plug in USB once. The protection circuit can stay off
  until then.
- The protection disconnects at about 2.4 V, at 4.3 V and on a short circuit.
- Eight cells (about 24 Ah) take over 2 days to charge at 0.5 A and over a day at 0.9 A.
  The charger's 5-hour safety timer is off for this reason.
- For temperature protection, fit a 10 kohm NTC on the middle pin and cut JP1.

## Connectors

| Connector   | Mates with                                 |
| ----------- | ------------------------------------------ |
| J2, battery | JST PH, 3-pin, 2 mm: 1 +, 2 NTC, 3 -       |
| J3, SEN63C  | JST GH, 6-pin (GHR-06V-S), 1.25 mm         |
| J4, display | The display's own 24-pin ribbon            |
| J5, light   | The display's own 6-pin frontlight ribbon  |
| J6, CO2     | JST SH, 4-pin, 1 mm: 1 GND, 2 3.3 V, 3 SDA, 4 SCL |

J4 and J5 have their contacts at the bottom, so both ribbons go in with their gold contacts
facing the board. For J4, pin 1 is marked on the back.

J5's pins run in the opposite order to the ribbon's, because the ribbon is flipped when it
goes in: J5 pins 1-2 are the cathode (K) and 5-6 the anode (A), as marked on the back.

**Only fit the 4.2" GDEY042T81-FL02.** Its light has seven LEDs in series, so J5 carries up to
21 V in use, and 38 V if the ribbon comes loose. That would destroy the light of the 1.54"
GDEY0154D67-FL04, whose LEDs need about 3 V.

R25 (18 ohm) sets the light to 11 mA at full brightness. The manufacturer's maximum is 15 mA.

## Placement in an enclosure

- Keep the antenna end clear of the batteries, metal and the display.
- Keep the SEN63C and the CO2 sensor board away from this board. The charger gives off about 1 W at full speed,
  which would raise the temperature reading.
- Espressif recommends 15 mm of clear space around the antenna. On this board the USB-C
  port is about 12 mm away and the button about 6 mm, so test the Wi-Fi range early. The
  changed footprint is in `monitor.pretty`.
- The USB-C port and the button face the top edge, so the case needs an opening for each.
- There are three holes for M2 screws. The 4.3 mm hole is for the display frame's post.
- Support the tail from behind when plugging in the display. In Disc v3 the sensor clamp does.
- Only [Disc v3](../prototypes/disc-v3/) fits this board. [Disc v2](../prototypes/disc-v2/) was
  made for revision 2, which is in the repository's history at commit `a9090fa`.

## Ordering

There are two boards to order: this one and the [CO2 sensor board](#co2-sensor-board). Their
[`fab/`](fab/) and [`co2-sensor/fab/`](co2-sensor/fab/) folders have the Gerber files, parts list
and part positions. These settings suit both:

| Setting             | Value                    |
| ------------------- | ------------------------ |
| Layers              | 2                        |
| Thickness           | 1.6 mm                   |
| Smallest track, gap | 0.15 mm                  |
| Smallest via        | 0.5 mm, with 0.3 mm hole |
| Assembly            | Top side only            |

- Check part rotations in the manufacturer's preview: their conventions differ from KiCad's.
- Buy the FS8205A in the SOT-23-6 package with pins S1, D, S2, G2, D, G1. Other versions
  exist with the same name.
- The SCD41 may go through the oven only once, and must not be washed or coated. Leave the
  film on top of it in place. Its readings settle within about 5 days after soldering.
- Stock and prices haven't been checked.

After changing a board, export its `fab/` files again.
