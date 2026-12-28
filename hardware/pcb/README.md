# Circuit boards

Two small boards joined by one 8-wire cable, made in KiCad 10:

| Charger board, 24 x 21.3 mm | Main board, 30.5 x 26.2 mm |
| :---: | :---: |
| <img src="charger/charger-top.png" width="380" alt="Charger board with USB-C, charger chip and battery connector"> | <img src="main/main-top.png" width="380" alt="Main board with ESP32-C6, sensor, display and charger connectors"> |
| [Schematic](charger/charger-schematic.pdf) | [Schematic](main/main-schematic.pdf) |

- **Charger board**: USB-C, 18650 charger (BQ24074) and battery protection.
- **Main board**: ESP32-C6-MINI-1, 3.3 V supply (TPS63031), one button, and connectors
  for the SEN63C and the GDEY0154D67 display.

The ESP32-C6, the charger chip and the battery connector show as bare pads because KiCad
has no 3D model for them. The antenna end of the ESP32-C6 sticks out about 6 mm past the
right edge of the main board.

**These boards have not been built or tested yet.** They pass KiCad's electrical and
design rule checks. Order a small batch first.

## The ESP32-C6 needs a firmware change

The current firmware is for the original ESP32, which has no USB of its own. The ESP32-C6
has USB serial and JTAG built in, so the one USB-C port charges, flashes, shows logs and
debugs. The firmware needs a new board definition and these pins:

| GPIO   | Signal     | Notes                                                    |
| ------ | ---------- | -------------------------------------------------------- |
| 0      | VBAT_ADC   | Half the battery voltage                                 |
| 1      | USB_PG_N   | Low when USB power is present                            |
| 2, 9   | BUTTON     | Low when pressed                                         |
| 3      | SEN_EN_N   | Low switches the sensor on; off by default               |
| 6, 7   | SDA, SCL   | 4.7 kohm pull-ups fitted                                 |
| 12, 13 | USB D-, D+ |                                                          |
| 14     | FAST_CHG   | High charges at 0.9 A; low (default) stays within 0.5 A  |
| 18     | BUSY       | Display                                                  |
| 19     | RES        | Display                                                  |
| 20     | D/C        | Display                                                  |
| 21     | CS         | Display                                                  |
| 22     | SCK        | Display                                                  |
| 23     | SDI        | Display                                                  |

- GPIO 0 to 7 work in deep sleep, so the button and USB power can wake the chip.
- A factory reset is up to the firmware, for example holding the button for 5 seconds.
- The USB port disappears in deep sleep, so the firmware should stay awake while USB_PG_N
  is low.
- Holding the button while power is applied starts the chip's download mode, which
  recovers a board that no longer flashes. With a battery connected, unplug it first, or
  hold the button and briefly short the TP1 pad to ground.
- Only set FAST_CHG high on a wall charger. A computer's port may allow just 0.5 A.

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

| Board   | Connector         | Mates with                                             |
| ------- | ----------------- | ------------------------------------------------------ |
| Charger | J2, battery       | JST PH, 3-pin: 1 +, 2 NTC, 3 -                         |
| Both    | J3 to J1, cable   | JST SH, 8-pin, 1 mm                                    |
| Main    | J2, SEN63C        | JST GH, 6-pin (GHR-06V-S), 1.25 mm                     |
| Main    | J3, display       | The display's own 24-pin ribbon                        |

The cable between the boards must join pin 1 to pin 1. Many ready-made JST SH cables are
reversed, so check with a multimeter before connecting it:

| Pin | Signal   | Pin | Signal   |
| --- | -------- | --- | -------- |
| 1   | VSYS     | 5   | GND      |
| 2   | GND      | 6   | USB_PG_N |
| 3   | USB D-   | 7   | FAST_CHG |
| 4   | USB D+   | 8   | VBAT_SNS |

The display connector has its contacts at the bottom, so the ribbon goes in with its gold
contacts facing the board. Pin 1 is marked on the back.

## Placement in an enclosure

- Keep the antenna end clear of the batteries, metal and the display.
- Keep the charger away from the SEN63C. It gets warm and would raise the readings.
- Each board has two holes for M2 screws. Use a plastic screw next to the antenna.
- The Disc v1 enclosure was made for other boards, so its mounting points don't fit these.

## Ordering

Each board has a `fab/` folder with the Gerber files, parts list and part positions.

| Setting             | Value                    |
| ------------------- | ------------------------ |
| Layers              | 4                        |
| Thickness           | 1.6 mm                   |
| Smallest track, gap | 0.15 mm                  |
| Smallest via        | 0.5 mm, with 0.3 mm hole |
| Assembly            | Top side only            |

- Check part rotations in the manufacturer's preview: their conventions differ from KiCad's.
- Buy the FS8205A in the SOT-23-6 package with pins S1, D, S2, G2, D, G1. Other versions
  exist with the same name.
- Stock and prices haven't been checked.

After changing a board, export its `fab/` files again.
