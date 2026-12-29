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

## Battery indicator

`src/battery.cpp` turns the battery voltage into a charge level and a warning.

- It is off on the ESP32-L, which can't measure a battery. On the
  [custom board](../hardware/pcb/), set `BATTERY_ADC` to 0 and `USB_POWER_N` to 1 in
  `src/main.cpp`.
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

`src/screen.cpp` draws the screen. Its fonts, Bodoni Moda and Jost, are converted
to bitmaps in `src/fonts/` by [`tools/make_fonts.py`](tools/make_fonts.py), which
explains how to regenerate them.
