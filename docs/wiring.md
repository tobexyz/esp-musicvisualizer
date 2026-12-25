# Wiring a LED strip to the ESP32

![Wiring of a WS2812 strip to an ESP32](wiring.svg)

Parts: an ESP32 board, a 5 V strip with WS2812B (or WS2812, SK6812 RGB, WS2813) LEDs, a **5 V power supply** that is big enough (below), a 300 to
500 Ω resistor, a 1000 µF capacitor (6.3 V or more), and optionally a 74AHCT125 (or 74HCT125) level shifter.

## Connections

| Strip | Connects to |
|---|---|
| `DIN` (data in; follow the arrow on the strip, the input end) | the data pin of the board (default **GPIO 16**) through the 330 Ω resistor |
| `GND` | `GND` of the power supply **and** `GND` of the board |
| `+5 V` | `+5 V` of the power supply (not the 3.3 V pin and not the board's 5 V pin for more than a few LEDs) |

* The capacitor goes across `+5 V` and `GND` of the strip, as close to its input end as you can; the stripe on the capacitor marks the minus leg (to `GND`).
* The resistor goes in the data wire, next to the first LED. Keep the data wire short (under 30 cm). It damps the spikes that destroy the first LED.
* The board is powered by its USB socket. To power it from the same supply, connect `+5 V` to its `5V`/`VIN` pin and **do not connect USB at the same time**
  (or put a Schottky diode in the board's 5 V line), or the two supplies fight.
* Switch the power of the strip on first or together with the board. Never connect or disconnect the data wire while the strip is powered.

### Level shifter (recommended for anything but a short strip)

A WS2812B at 5 V wants a data high of at least 0.7 × 5 V = **3.5 V**; the ESP32 gives 3.3 V. Short strips with a short wire usually work anyway,
long ones flicker or show wrong colours at the first LEDs. A 74AHCT125 (3.3 V in, 5 V out; power it from the 5 V of the strip, tie the unused inputs
to GND) between the board and the resistor fixes that. Without the shifter, keep the wire short and use the first LED as the "shifter": a
sacrificial pixel powered at 4.3 to 4.5 V (a diode in its +5 V) lowers the high threshold of the whole chain.

## Which pin

The default is **GPIO 16** (**GPIO 4** on the ESP32-C3, which has no GPIO 16 on its boards); set the pin in the web UI (*Strip & colors*). Choose an output pin that is free on your board:

* **ESP32** (classic): good pins are 4, 5, 13, 14, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33. Avoid 0, 2, 12, 15 (they decide how the chip
  boots), 6 to 11 (the flash), and 34 to 39 (**inputs only**: a strip on them stays dark). On modules with PSRAM (ESP32-WROVER) 16 and 17 belong
  to the PSRAM: use 18 instead.
* **ESP32-S3**: avoid 0, 3, 45, 46 (boot), 19 and 20 (USB), and the pins of the flash and the PSRAM (26 to 37 on most boards). 4 to 18 are safe.
  The settings accept pins up to 39.
* **ESP32-C3**: avoid 2, 8, 9 (boot), 18 and 19 (USB). 0, 1, 3 to 7, 10 are safe. The ESP32-C3 Super Mini has its own page with a wiring diagram: [esp32-c3-supermini.md](esp32-c3-supermini.md).

Check the pinout of your board. The *Test* buttons of the web UI light the whole strip red, green or blue for three seconds, which shows at once
whether the pin and the colour order are right (if the red test is green, choose the order `RGB`; the usual WS2812B is `GRB`).

## How many LEDs?

The settings accept **1 to 1000** LEDs. What really limits you:

| Limit | Value |
|---|---|
| **Power** | up to 60 mA per LED at full white (20 mA per colour): 60 LEDs 3.6 A, 150 LEDs 9 A, 300 LEDs 18 A. Music pictures rarely light everything white; the default brightness (128 of 255, with gamma) is about a fifth of that. Size the supply for the brightness you use; the web UI shows the full white figure for the LED count you enter. |
| **Voltage drop** | the copper of a strip carries a few amps only. Feed +5 V and GND **at both ends** (and in the middle every 2 m or every 150 LEDs for 60 LEDs/m, every 1 m for 144 LEDs/m) with thick wire, or the far end turns reddish and dim. |
| **Refresh time** | every LED takes 30 µs (800 kHz, 24 bits) and the strip needs a 300 µs pause: 60 LEDs 2.1 ms, 150 LEDs 4.8 ms, 300 LEDs 9.3 ms, 500 LEDs 15.3 ms, **1000 LEDs 30 ms**. The picture is drawn every 16 ms (60 a second), so up to about 500 LEDs get 60 pictures a second and 1000 LEDs about 30. The server sends at most 50 data sets a second anyway. |
| **Memory** | about 20 bytes of RAM per LED in this firmware (colour buffers, bars, the preview of the web UI) plus the buffer of the LED driver, which is bigger. With Wi-Fi the ESP32 has roughly 200 KB free. 1000 LEDs are expected to fit but were **not measured**. |

Recommended: **up to 300 LEDs** on a first start, a few hundred when you have fed the power in several places. Larger installations are better
split into several strips with their own devices (the device is cheap; each follows the same music in step, because each estimates the clock
of the server by itself).
