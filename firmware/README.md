# Firmware

A [PlatformIO](https://platformio.org/) project for the ESP32, using the Arduino
framework.

Readings go to the serial log every 5 seconds and to the display every 30
seconds. CO2 shows `--` for up to 24 seconds after power-up, until the sensor has
its first value.

## Flash and watch the log

Needs [uv](https://docs.astral.sh/uv/); PlatformIO runs through it. From the
repository root:

```bash
uvx --from platformio pio run -d firmware -t upload -t monitor
```

Press Ctrl+C to leave the log.

## Boards and displays

`platformio.ini` has a build for each combination. Choose one with `-e`, for example
`-e esp32-l-round`. The pins are in `src/config.h`.

| Build           | Board                                    | Display and screen                | State                      |
| --------------- | ---------------------------------------- | --------------------------------- | -------------------------- |
| `esp32-l`       | Good Display ESP32-L                     | 1.54", square                     | The default                |
| `esp32-l-round` | Good Display ESP32-L                     | 4.2", round, for Disc v3          | Compiles; not tried yet    |
| `monitor`       | [Custom board](../hardware/pcb/), rev. 3 | 4.2", round, for Disc v3          | Not compiled or tried yet  |
| `monitor-check` | None: only checks that the code compiles | As `monitor`, on the wrong chip   | Compiles                   |

`monitor` needs the ESP32-C6 tools, which PlatformIO downloads on the first build.

### Square screen

The `esp32-l` build for the 1.54" display, drawn with sample values. The battery screens only
appear on a board that can measure the battery.

| Typical | High | Starting up |
| :---: | :---: | :---: |
| <img src="../docs/screens/readings.png" width="200" alt="Typical readings"> | <img src="../docs/screens/high-readings.png" width="200" alt="High readings"> | <img src="../docs/screens/starting-up.png" width="200" alt="Dashes instead of values"> |
| **Sensor not found** | **On the battery** | **On USB power** |
| <img src="../docs/screens/no-sensor.png" width="200" alt="No sensor, check the wiring"> | <img src="../docs/screens/battery-normal.png" width="200" alt="Small battery gauge in the frame"> | <img src="../docs/screens/battery-usb.png" width="200" alt="Small lightning bolt in the frame"> |
| **Low** | **Critical** | **Empty** |
| <img src="../docs/screens/battery-low.png" width="200" alt="Black plaque that says Charge soon"> | <img src="../docs/screens/battery-critical.png" width="200" alt="White on black, Charge now"> | <img src="../docs/screens/battery-empty.png" width="200" alt="Battery empty, plug in USB-C"> |

The round version is in the [main README](../README.md#screen).

## Frontlight

On the custom board, the button on the top edge switches the display's light on and off. It
fades over 0.4 seconds.

- On the battery it goes off by itself after a minute. On USB power it stays on.
- The highest brightness, `LIGHT_LEVEL`, is in `src/light.cpp`. The times are in
  `src/light_switch.h`.
- The button is read 100 times a second beside the main loop, so it also works while the
  screen refreshes.

## Battery indicator

`src/battery.cpp` turns the battery voltage into a charge level and a warning.

- It is off on the ESP32-L, which can't measure a battery, and on for the
  [custom board](../hardware/pcb/).
- The voltage curve is typical for a Li-ion cell. Check it against a real discharge once
  the cells are chosen.
- The screen shows no percentage, because voltage gives only a rough estimate. The serial
  log has the estimate and the voltage.
- At 3.2 V the monitor shows the "Battery empty" screen and sleeps until USB is plugged in.

### See it without a battery

The demo build steps through the battery screens on the real display, 30 seconds each:
healthy, low, critical, empty, then USB power. Air readings are real.

```bash
uvx --from platformio pio run -d firmware -e battery-demo -t upload -t monitor
```

In the empty step the monitor really does sleep, then restarts, so CO2 shows dashes again
for up to 24 seconds. The log may show the battery as empty: that is part of the demo. To
leave the demo, [flash the normal firmware](#flash-and-watch-the-log).

## Screen design

`src/screen.cpp` draws the square screen and `src/screen_round.cpp` the round one. The fonts, Bodoni Moda and Jost, are converted
to bitmaps in `src/fonts/` by [`tools/make_fonts.py`](tools/make_fonts.py), which
explains how to regenerate them. The two largest sizes were enlarged from the 62 pixel one by
[`tools/enlarge_font.py`](tools/enlarge_font.py).
