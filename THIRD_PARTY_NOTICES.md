# Third-party notices

The firmware of esp-musicvisualizer is licensed under the GNU General Public License version 3 (see `LICENSE`). It is built with the following libraries and frameworks, which are not
part of this repository and keep their own licenses. The firmware files that CI builds contain them; this file carries their notices with them.

| Component | License | Copyright / source |
|---|---|---|
| [esp-sendspin-core](https://github.com/tobexyz/esp-sendspin-core) (the Sendspin protocol) | GPL-3.0 | same author as this project |
| [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) (drives the LED strip) | LGPL-3.0 | Adafruit Industries and contributors; the license text is in the library's `COPYING` |
| [Arduino core for the ESP32](https://github.com/espressif/arduino-esp32) | LGPL-2.1 | Espressif Systems and contributors |
| [ESP-IDF](https://github.com/espressif/esp-idf) | Apache-2.0 | Espressif Systems |

The LGPL libraries are used unmodified and the firmware can be rebuilt from this repository with `pio run`, with another version of them if you wish.
The development tools (PlatformIO, the compiler) are not part of the firmware.

## Names

Sendspin is a trademark of the Open Home Foundation. ESP32 and ESP-IDF are trademarks of Espressif Systems; Arduino of its owner; Adafruit and NeoPixel of Adafruit Industries; Wi-Fi of
the Wi-Fi Alliance. They are named here to say what this project works with, not as a claim to them. This project is independent.
