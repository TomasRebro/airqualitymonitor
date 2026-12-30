# Firmware

A [PlatformIO](https://platformio.org/) project for the ESP32, using the Arduino
framework.

On the ESP32-L, readings go to the serial log every 5 seconds and to the display every 30
seconds. CO2 shows `--` for up to 24 seconds after power-up, until the sensor has
its first value. The custom board [measures less often](#saving-the-batteries), to save its
batteries.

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
| `monitor`       | [Custom board](../hardware/pcb/), rev. 3 | 4.2", round, for Disc v3          | Compiles; not tried yet    |
| `monitor-check` | None: only checks that the code compiles | As `monitor`, on the wrong chip   | Compiles                   |

`monitor` needs a newer version of Arduino, and PlatformIO keeps only one version in its usual
folder. Give this build a folder of its own, or neither build will find the right one:

```bash
PLATFORMIO_CORE_DIR=~/.platformio-esp32c6 uvx --from platformio pio run -d firmware -e monitor -t upload -t monitor
```

The first build downloads the ESP32-C6 tools, which take up about 10 GB.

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

## Saving the batteries

The custom board has two sensors, and each does what it needs the least power for:

| Sensor | Measures                        | How often        | In between             |
| ------ | ------------------------------- | ---------------- | ---------------------- |
| SCD41  | CO2, temperature, humidity      | Every 5 minutes  | On, about 0.5 mA on average |
| SEN63C | Particulate matter              | Every 10 minutes | Off. It draws 75 mA when on |

- The SEN63C runs for about 34 seconds each time: 30 until its readings are stable, then five
  readings, which are averaged.
- The ESP32-C6 is in deep sleep in between. The light's button wakes it, and so does USB power.
  On USB power it stays awake, because the USB port disappears during sleep.
- After power-up, CO2 appears after about 10 seconds and particulate matter after 40.
- The SCD41 calibrates itself, but only if it gets fresh outdoor air about once a week. Air
  the room well, or its CO2 readings will drift.
- `TEMPERATURE_OFFSET` in `src/co2_sensor.cpp` is a guess. Compare the temperature with a good
  thermometer once the case is built.

**Expected battery life**, calculated for four cells of 3000 mAh with 15% kept in reserve. It
hasn't been measured, and leaves out the light, which draws about as much as the SEN63C:

| Particulate matter every | Average current | Battery life   |
| ------------------------ | --------------- | -------------- |
| **10 minutes**           | 4.9 mA          | About 12 weeks |
| 15 minutes               | 3.5 mA          | About 17 weeks |
| 30 minutes               | 2.1 mA          | About 29 weeks |

To change it, set `PARTICLE_INTERVAL_S` in `src/main.cpp` to a multiple of 5 minutes. Keep the
5 minutes for CO2: the SCD41's self-calibration expects it.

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

## CO2 advice

The line under the CO2 value says whether to open a window. The limits, 1200 and 2000 ppm, are
`CO2_ELEVATED` and `CO2_HIGH` in `src/drawing.cpp`. The German Environment Agency calls CO2
elevated from 1000 ppm and unacceptable above 2000. The first limit is a little higher, because
an occupied room often passes 1000.

## Screen design

`src/screen.cpp` draws the square screen and `src/screen_round.cpp` the round one. The fonts, Bodoni Moda and Jost, are converted
to bitmaps in `src/fonts/` by [`tools/make_fonts.py`](tools/make_fonts.py), which
explains how to regenerate them. The two largest sizes were enlarged from the 62 pixel one by
[`tools/enlarge_font.py`](tools/enlarge_font.py).
