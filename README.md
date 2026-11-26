# FUSEntinel

PlatformIO firmware for checking a passive wiring harness with the Waveshare ESP32-S3-AMOLED-1.91. It scans the expected source-to-input connections, displays `IO` in green or `NIO` in red, and prints each result over serial at 115200 baud.

## Wiring map

| Drive pin | Expected input |
| --- | --- |
| GP17 | GP36 |
| GP16 | GP35 |
| GP10 | GP34 |
| GP4 | GP21 |
| GP38 | GP26 |
| GP37 | GP33 |

The scan repeats once per second. A route is `IO` only when its expected input reads high and no other monitored input reads high. GPIO17 is also the AMOLED reset pin; the firmware leaves it high after display initialization, so GP36 is excluded from unexpected-input checks for the other routes.

Use this only with an unpowered, passive harness. The tester drives 3.3V logic; do not connect it to powered circuitry or any signal above 3.3V. Add a series resistor (for example, 1 kOhm) to each driven line when testing unknown wiring.

## Build

```sh
pio run
```

## Upload

Connect the board over USB, then run:

```sh
pio run -t upload
```

## Serial monitor

```sh
pio device monitor
```

