# airqualitymonitor

An ESP32 air quality monitor. It reads CO2, temperature, humidity and particulate
matter (PM1, PM2.5, PM4, PM10) from a Sensirion SEN63C and shows them on an
e-paper display.

The goal is a monitor that runs for months on Li-ion batteries without charging. The
custom [circuit board](hardware/pcb/) is designed for that: a Sensirion SCD41 measures CO2,
temperature and humidity with little power, so the SEN63C only runs for half a minute every 10
minutes. By calculation it lasts
[about 12 weeks](firmware/README.md#saving-the-batteries), but it hasn't been built yet. The
current build, made from ready-made boards, runs all the time and is best powered over USB.

## Screen

The "Maison" design on the 4.2" display, drawn by the firmware's own code with sample values.
Only this circle of the display is visible in the case:

| Typical readings | High readings |
| :---: | :---: |
| <img src="docs/screens/round-readings.png" width="300" alt="CO2 812 ppm, the air is fresh, 22.4 degrees Celsius, 41% humidity, PM1 3.1, PM2.5 4.6, PM4 5.0, PM10 5.2"> | <img src="docs/screens/round-high-readings.png" width="300" alt="CO2 1648 ppm, open a window, 28.8 degrees Celsius, 68% humidity, PM1 18.8, PM2.5 28.4, PM4 30.8, PM10 38.8"> |
| **Starting up** | **Sensor not found** |
| <img src="docs/screens/round-starting-up.gif" width="300" alt="Animation: a dandelion grows and opens its seeds one by one, the wind carries them away, and then the readings appear. One moment, measuring the air"> | <img src="docs/screens/round-no-sensor.png" width="300" alt="No sensor, check the wiring"> |

After power-up a dandelion keeps time while the sensors get ready. Its seeds open one by one,
clockwise, and a gust of wind carries them away when the readings are due. That takes up to 24
seconds, or about 40 on the custom board.

Particulate matter is in µg/m³. Dashes mean that a sensor has no value.

The line under the CO2 value says what to do:

| CO2 | The screen says |
| --- | --- |
| Below 1200 ppm | The air is fresh |
| 1200 to 1999 ppm | **Open a window**, on a black plaque |
| 2000 ppm or more | **Open a window now**, on a black plaque |

It only looks at CO2, so smoke or dust doesn't change it.

The current build has a 1.54" display. Its [square version](firmware/README.md#square-screen) shows
the same readings.

### Turned off

The monitor has no power switch. For shipping or storage it goes to sleep and shows how to turn it
on, which e-paper does without power. The arrow points at the button on the top edge:

<img src="docs/screens/round-turned-off.png" width="300" alt="An arrow points up. To turn on, hold the top button for 3 seconds, or plug in USB-C. Below, a moon and stars: asleep"> <img src="docs/screens/round-turned-on.gif" width="300" alt="Animation: the moon gives way to a dandelion that says Thank you for bringing me home, and then the readings appear">

Then the dandelion grows, and the monitor thanks its owner for bringing it home. To turn the monitor off again,
[hold the button for 10 seconds](firmware/README.md#turning-off-and-on). This needs the custom
[circuit board](hardware/pcb/) and hasn't been tested on it yet.

### Battery

A small gauge at the bottom of the ring shows the charge. It stays out of the way until the
battery needs charging:

| On USB power | Low, about 15% |
| :---: | :---: |
| <img src="docs/screens/round-battery-usb.png" width="300" alt="The typical readings with a small lightning bolt instead of the battery gauge"> | <img src="docs/screens/round-battery-low.png" width="300" alt="A black plaque under the readings says Charge soon"> |
| **Critical, about 5%** | **Empty** |
| <img src="docs/screens/round-battery-critical.png" width="300" alt="The whole screen is white on black, with a white plaque that says Charge now"> | <img src="docs/screens/round-battery-empty.png" width="300" alt="An empty battery, Battery empty, readings have stopped, plug in USB-C"> |

E-paper keeps its last image without power. The monitor therefore replaces the readings
before it shuts down, so it never goes on showing old air quality.

The current build has no way to measure a battery, so it shows none of this. The indicator
needs the custom [circuit board](hardware/pcb/) and hasn't been tested on a real battery.

## Enclosure

[Disc v3](hardware/prototypes/disc-v3/) is a 3D-printable disc for a wall or a desk, 130 mm
across and 45 mm deep. A round opening shows a 62 mm circle of a 4.2" display, and a button on
the top edge switches the display's light on. It holds the custom
[circuit board](hardware/pcb/) and four 18650 battery cells, and charges over USB-C:

![Exploded view of the Disc v3 enclosure](hardware/prototypes/disc-v3/disc_v3_exploded.png)

An [oak front](hardware/prototypes/disc-v3/README.md#oak-front) can replace the printed shell.
The disc is then 132 mm across and 52 mm deep:

<img src="hardware/prototypes/disc-v3/disc_oak_front.jpg" width="800" alt="Rendering of Disc v3 with the oak front on a wall, by day and at night with the light on">

The case, the oak front and the board haven't been made yet. [Disc v2](hardware/prototypes/disc-v2/)
has the smaller 1.54" display and an earlier version of the board. The larger
[Disc v1](hardware/prototypes/disc-v1/) was designed for the ready-made boards and eight cells.

## Repository layout

- [`firmware/`](firmware/): the ESP32 program, and how to build and flash it
- [`hardware/`](hardware/): parts list, wiring, circuit board and enclosure prototypes
- [`landing/`](landing/): draft page to test interest in the monitor. Reservations are closed
- [`docs/`](docs/): images used in this README

## To do

- [ ] Fit 10 kohm pull-up resistors on SDA and SCL, then raise `I2C_FREQUENCY_HZ`
      in [`firmware/src/config.h`](firmware/src/config.h) from 10 kHz to 100 kHz.
- [ ] Build and test the [custom circuit board](hardware/pcb/) and its CO2 sensor board, and
      test the firmware on them.
- [ ] Measure the real battery life, and set the SCD41's temperature offset in the case.
- [ ] Choose the Li-ion batteries.

## License

[MIT](LICENSE), except the fonts in [`firmware/src/fonts/`](firmware/src/fonts/),
which are under the SIL Open Font License 1.1.
