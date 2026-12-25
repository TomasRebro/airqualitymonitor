# airqualitymonitor

An ESP32 air quality monitor. It reads CO2, temperature, humidity and particulate
matter (PM1, PM2.5, PM4, PM10) from a Sensirion SEN63C and shows them on a 1.54"
e-paper display.

## Repository layout

- [`firmware/`](firmware/): the ESP32 program, and how to build and flash it
- [`hardware/`](hardware/): parts list and wiring

## To do

- [ ] Fit 10 kohm pull-up resistors on SDA and SCL, then raise `I2C_FREQUENCY_HZ`
      in [`firmware/src/main.cpp`](firmware/src/main.cpp) from 10 kHz to 100 kHz.

## License

[MIT](LICENSE), except the fonts in [`firmware/src/fonts/`](firmware/src/fonts/),
which are under the SIL Open Font License 1.1.
