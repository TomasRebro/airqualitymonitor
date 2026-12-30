# Hardware

The parts and wiring below are for the current build, made from ready-made boards. A custom
board that replaces them is in [Circuit board](#circuit-board).

## Parts

| Part            | Model                                                            |
| --------------- | ---------------------------------------------------------------- |
| Main board      | [Good Display ESP32-L][board] (ESP32-WROOM-32D)                  |
| Display         | [Good Display GDEY0154D67-FL04][display], 200x200, SSD1681       |
| Display adapter | [Good Display DESPI-C02][adapter], 24-pin                        |
| Sensor          | [Sensirion SEN63C][sensor], I2C address 0x6B                     |
| Resistors       | 2 x 10 kohm, I2C pull-ups (**not fitted yet**)                   |

[board]: https://www.good-display.com/product/338.html
[display]: https://www.good-display.com/product/257.html
[adapter]: https://www.good-display.com/product/516.html
[sensor]: https://sensirion.com/products/catalog/SEN63C

## Circuit board

- [Monitor board](pcb/): USB-C charging for 18650 cells, and an ESP32-C6 with connectors
  for the sensors and display (**not built yet**)
- [CO2 sensor board](pcb/README.md#co2-sensor-board): a small board with a Sensirion SCD41, which
  measures CO2 with less power than the SEN63C (**not built yet**)

## Enclosure prototypes

- [Disc v3](prototypes/disc-v3/): a 130 mm disc with a 4.2" display behind a round opening, for
  the custom board and four cells (**not printed yet**)
- [Disc v2](prototypes/disc-v2/): the same size with the 1.54" display, for the previous
  revision of the board (**not printed yet**)
- [Disc v1](prototypes/disc-v1/): a 160 mm disc for the ready-made boards and eight cells

## Sensor wiring

| SEN63C pin | ESP32-L       |
| ---------- | ------------- |
| 1 VDD      | 3V3 (not 5V)  |
| 2 GND      | GND           |
| 3 SDA      | SDA (GPIO 21) |
| 4 SCL      | SCL (GPIO 22) |

SDA and SCL each need a 10 kohm pull-up resistor to 3V3. Until those are fitted,
the firmware runs the I2C bus at 10 kHz instead of 100 kHz.

Sensirion recommends a sensor cable shorter than 10 cm, or a shielded one.

## Display wiring

The adapter plugs into the 8-pin socket (P5) on the ESP32-L, which fixes these
connections:

| Display | GPIO |
| ------- | ---- |
| BUSY    | 13   |
| RES     | 12   |
| D/C     | 14   |
| CS      | 27   |
| SCK     | 18   |
| SDI     | 23   |

- Unplug USB before connecting or removing the display's ribbon cable.
- Insert the 24-pin ribbon with the screen and gold contacts facing up.
- Keep the jumper on P3, which powers the adapter.
- Set the adapter's RESE switch to 2.2 ohm (3 on older versions).
- The DESPI-E01 adapter also fits the ribbon but, unmodified, does not power this
  display: it leaves pin 16 (VCI) unconnected from 3.3 V.
- The display's 6-pin frontlight ribbon is not used.
