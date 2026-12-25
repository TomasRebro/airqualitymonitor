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
