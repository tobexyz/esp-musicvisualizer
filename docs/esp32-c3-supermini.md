# The ESP32-C3 Super Mini

A small board (about 23 x 18 mm, USB-C, 4 MB flash, 400 KB RAM, one 160 MHz RISC-V core, Wi-Fi 2.4 GHz and Bluetooth LE, no Bluetooth Classic) that is enough for this
visualizer: it needs no audio output, only Wi-Fi, the Sendspin handshake and one data pin for the strip.

> **Status.** The firmware for this board is built by the CI (environment `esp32-c3-supermini`) and the pins are tested on the computer, but it has **not been run on a Super Mini
> yet**. The first run on a real board is task 17 in `.claude/specs/2026-12-05-esp-musicvisualizer/tasks.md`.

## Build and flash

```
pio run -e esp32-c3-supermini -t upload
pio device monitor
```

The environment is the ESP32-C3 DevKitM-1 board definition of PlatformIO with the USB serial of the chip switched on (`ARDUINO_USB_CDC_ON_BOOT`): the Super Mini has no
USB-serial chip, the USB-C socket is the USB of the ESP32-C3 itself. Without a build environment, the `firmware.bin` of the CI can be flashed with the web UI of a device
that is already running (*System*, *Update*) or with `esptool`.

If the computer does not see the board (a new board, or a firmware that crashes at start): hold the **BOOT** button, press and release **RST** (or plug in the USB cable while
holding BOOT), then release BOOT. The chip is then in its download mode and shows up as a serial port.

## Pins

The defaults of a C3 build (`lib/viz_core/src/viz_board.h`):

| Function | Pin |
|---|---|
| Strip data (`DIN`) | **GPIO 4** (the settings page lets you choose another) |
| BOOT button (10 s held: the settings and the network are erased) | **GPIO 9** |

Check the silkscreen of your board: the right header, from the USB socket down, is `5V`, `G`, `3V3`, `4`, `3`, `2`, `1`, `0`; the left header is `5`, `6`, `7`, `8`, `9`, `10`,
`20`, `21`. GPIO 4 sits next to the power pins, which keeps the wiring short.

Other pins for the strip: 0, 1, 3, 5, 6, 7, 10 are safe. Avoid 2, 8 and 9 (they decide how the chip starts; GPIO 8 also drives the blue LED of the board, GPIO 9 is the BOOT
button), and 20 and 21 (the UART pins). GPIO 12 to 17 are the flash of the chip and not on the board; 18 and 19 are the USB.

## Wiring

![Wiring of a WS2812 strip to the ESP32-C3 Super Mini](wiring-esp32-c3-supermini.svg)

* `G` of the board, the `GND` of the strip and the `GND` of the 5 V power supply are connected together.
* `GPIO 4` goes through a 330 Ω resistor (next to the first LED) to `DIN` of the strip.
* The strip's `+5 V` comes from the **power supply**, not from the board. A 1000 µF capacitor sits across the strip's `+5 V` and `GND`.
* The board is powered by its USB-C socket. Leave the `5V` and `3V3` pins unconnected. (If you want one supply for both, feed the board's `5V` pin from the same 5 V and
  do **not** connect USB at the same time.)
* The C3 gives 3.3 V on the data pin, a short strip with a short wire usually works; for a long strip use a 74AHCT125 level shifter, see [wiring.md](wiring.md) (the
  levels, the power budget and the number of LEDs are the same as for any other board).

## Good to know

* **Antenna.** The board has a small ceramic antenna; the range is shorter than that of a board with a PCB or external antenna. Place it away from the strip's power wires and
  not behind metal.
* **Weak radio.** Many Super Mini clones have a poor antenna match: the setup network is hard to see, or the connection drops, at the default transmit power. The firmware for this
  board (`esp32-c3-supermini`) therefore starts the radio at **8.5 dBm** (`VIZ_WIFI_TX_POWER` in `platformio.ini`; the other boards keep the default). On a first test the setup
  network `MusicViz-XXXX` was not visible with the default power, although the monitor reported it as up. If the range is too small with the lower power, remove the flag and tell
  me what you see. The monitor prints the power in use at start (`transmit power`, in units of 0.25 dBm: 34 is 8.5 dBm).
* **One core.** The C3 has a single core: the Sendspin task, the LED task and the web server share it. The firmware creates its tasks without a core on single-core chips; how
  the picture holds up at 60 pictures a second with a long strip while Wi-Fi is busy is **not measured**.
